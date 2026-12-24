#include "syntax/syntax.hh"
#include "ve/renderer.hh"

#include <SDL_error.h>
#include <SDL_video.h>
#include <SDL_vulkan.h>
#include <chrono>
#include <set>

namespace {

// Check through available validation layers for the desired one
must_use auto hasLayer(const qsr::Vec<vk::LayerProperties>& available_layers, std::string_view name)
    -> bool {
    for (const vk::LayerProperties& layer : available_layers) {
        if (name == layer.layerName) {
            return true;
        }
    }

    return false;
}

// Check through available extensions for the desired one
must_use auto hasExtension(const qsr::Vec<vk::ExtensionProperties>& available_extensions,
                           std::string_view name) -> bool {
    for (const vk::ExtensionProperties& extension : available_extensions) {
        if (name == extension.extensionName) {
            return true;
        }
    }

    return false;
}

auto appendUnique(qsr::Vec<qsr::Str>& extensions, qsr::Str name) {
    for (const qsr::Str& existing : extensions) {
        if (std::string_view(existing) == std::string_view(name)) {
            return;
        }
    }

    extensions.push_back(std::move(name));
}

}; // namespace

using namespace qsr::ve;

auto Renderer::createInstance() -> void {
    auto start = std::chrono::steady_clock::now();

#ifdef DEBUG_MODE
    constexpr Str validation_layer_name = "VK_LAYER_KHRONOS_validation";

    const auto available_layers = context_.enumerateInstanceLayerProperties();

    Vec<Str> enabled_layers{};

    if (!::hasLayer(available_layers, validation_layer_name)) {
        throw RuntimeError(
            "Required validation layer is unavailable. Is Vulkan installed properly?: {}",
            String(validation_layer_name));
    }

    enabled_layers.push_back(validation_layer_name);
#endif

    // Due to the fact that SDL is a C library, this
    // function needs to be called twice
    u32 extension_count = 0;

    if (SDL_Vulkan_GetInstanceExtensions(window_.nativeHandle(), &extension_count, nullptr) !=
        SDL_TRUE) {
        throw RuntimeError("SDL extension query failed: {}", SDL_GetError());
    }

    Vec<Str> sdl_extensions(extension_count);

    if (SDL_Vulkan_GetInstanceExtensions(window_.nativeHandle(), &extension_count,
                                         sdl_extensions.data()) != SDL_TRUE) {
        throw RuntimeError("SDL extension retrieval failed: {}", SDL_GetError());
    }

    const auto availableExtensions = context_.enumerateInstanceExtensionProperties();

    Vec<Str> enabledExtensions{};

    for (Str extension : sdl_extensions) {
        if (!::hasExtension(availableExtensions, extension)) {
            throw RuntimeError("Required Vulkan instance extension is unavailable: {}",
                               String(extension));
        }

        ::appendUnique(enabledExtensions, extension);
    }

#ifdef DEBUG_MODE
    if (!::hasExtension(availableExtensions, VK_EXT_DEBUG_UTILS_EXTENSION_NAME)) {
        throw RuntimeError("VK_EXT_debug_utils is unavailable");
    }

    ::appendUnique(enabledExtensions, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
#endif
    apiVersion_ = context_.enumerateInstanceVersion();

    if (apiVersion_ < VK_API_VERSION_1_4) {
        const auto msg =
            std::format("Vulkan Version {}.{} detected. Vulkan 1.4 is preferred."
                        "Some features may not work properly.",
                        VK_API_VERSION_MAJOR(apiVersion_), VK_API_VERSION_MINOR(apiVersion_));
        ::qlog(msg, ::LogLevel::Warn);
    }

    // Actually making the damn instance
    vk::ApplicationInfo appInfo{};
    appInfo.pApplicationName = "Quasar";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "QuasarEngine";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = apiVersion_;
    vk::InstanceCreateInfo instanceCI{};
    instanceCI.pApplicationInfo = &appInfo;
#ifdef DEBUG_MODE
    instanceCI.enabledLayerCount = static_cast<u32>(enabled_layers.size());
    instanceCI.ppEnabledLayerNames = enabled_layers.data();
#endif
    instanceCI.enabledExtensionCount = static_cast<u32>(enabledExtensions.size());
    instanceCI.ppEnabledExtensionNames = enabledExtensions.data();

    // RAII functions automatically throw exceptions if things go wrong
    instance_ = vk::raii::Instance(context_, instanceCI);

    auto end = std::chrono::steady_clock::now();

    ::qlog(std::format("vkInstance created in {} ms", ::elapsed(start, end, ::Time::Millis)),
           ::LogLevel::Info);
}

auto Renderer::createSurface() -> void {
    const auto native_window = window_.nativeHandle();

    if (native_window == nullptr) {
        throw RuntimeError("SDL Window Handle is null");
    }

    VkSurfaceKHR raw_surface = VK_NULL_HANDLE;

    if (SDL_Vulkan_CreateSurface(native_window, *instance_, &raw_surface) != SDL_TRUE) {
        throw RuntimeError("SDL Vulkan surface creation failed");
    }

    surface_ = vk::raii::SurfaceKHR{instance_, raw_surface};

    ::qlog("Vulkan surface created successfully", ::LogLevel::Info);
}

auto Renderer::createPhysicalDevice() -> void {
    auto devices = instance_.enumeratePhysicalDevices();

    if (devices.empty())
        throw RuntimeError("No Vulkan-Compatible physical devices found.");

    // Simple device selection for now
    // TODO: Once logical device is done, implement more complex scoring
    physicalDevice_ = std::move(devices.front());

    const auto props = physicalDevice_.getProperties();

    ::qlog(std::format("Selected physical device: {}", std::string_view(props.deviceName)),
           ::LogLevel::Info);
}

auto Renderer::createQueueFamilies() -> void {
    const auto families = physicalDevice_.getQueueFamilyProperties();

    QueueFamilyIndices indices{};

    for (u32 i = 0; i < families.size(); ++i) {
        const auto flags = families[i].queueFlags;

        if (physicalDevice_.getSurfaceSupportKHR(i, *surface_) == true) {
            indices.present = i;
        }

        if (flags & vk::QueueFlagBits::eGraphics) {
            indices.graphics = i;
        }

        if (flags & vk::QueueFlagBits::eCompute) {
            if (!queueFamilyIndices_.compute || !(flags & vk::QueueFlagBits::eGraphics)) {
                indices.compute = i;
            }
        }

        if (flags & vk::QueueFlagBits::eTransfer) {
            if (!queueFamilyIndices_.transfer || (!(flags & vk::QueueFlagBits::eGraphics) &&
                                                  !(flags & vk::QueueFlagBits::eCompute))) {
                indices.transfer = i;
            }
        }
    }

    if (!indices.graphics) {
        throw RuntimeError{"No graphics queue family found"};
    }

    ::qlog(std::format("Using queue family: {} for graphics", indices.graphics.value()),
           ::LogLevel::Info);

    if (!indices.compute) {
        throw RuntimeError{"No compute queue family found"};
    }

    ::qlog(std::format("Using queue family: {} for compute", indices.compute.value()),
           ::LogLevel::Info);

    if (!indices.present) {
        throw RuntimeError{"No present queue family found"};
    }

    ::qlog(std::format("Using queue family: {} for presentation", indices.present.value()),
           ::LogLevel::Info);

    // The transfer queue isn't necessary
    if (!indices.transfer) {
        ::qlog("No transfer queue family", ::LogLevel::Warn);
    } else {
        ::qlog(std::format("Using queue family: {} for transfer", indices.transfer.value()),
               ::LogLevel::Info);
    }

    queueFamilyIndices_ = indices;
}

auto Renderer::createLogicalDevice() -> void {
    auto start = std::chrono::steady_clock::now();

    if (!queueFamilyIndices_.isComplete()) {
        throw RuntimeError("Logical device creation failed. Incomplete queue families");
    }

    constexpr auto queue_priority = 1.0f;

    // Deduplicate queue families if they're both the same
    const std::set<u32> unique_families{
        queueFamilyIndices_.graphics.value(), queueFamilyIndices_.present.value()};

    Vec<vk::DeviceQueueCreateInfo> queueCIs{};

    queueCIs.reserve(unique_families.size());

    for (const u32 family : unique_families) {
        vk::DeviceQueueCreateInfo queueCI{};
        queueCI.queueFamilyIndex = family;
        queueCI.queueCount = 1;
        queueCI.pQueuePriorities = &queue_priority;
        queueCIs.emplace_back(queueCI);
    }

    // Required device extensions
    const Arr<Str, 1> deviceExtensions{vk::KHRSwapchainExtensionName};

    vk::PhysicalDeviceVulkan12Features vk12Features{};
    vk12Features.descriptorIndexing = true;
    vk12Features.shaderSampledImageArrayNonUniformIndexing = true;
    vk12Features.descriptorBindingVariableDescriptorCount = true;
    vk12Features.runtimeDescriptorArray = true;
    vk12Features.bufferDeviceAddress = true;
    vk12Features.timelineSemaphore = true;

    vk::PhysicalDeviceVulkan13Features vk13Features{};
    vk13Features.pNext = &vk12Features;
    vk13Features.synchronization2 = true;
    vk13Features.dynamicRendering = true;

    vk::PhysicalDeviceFeatures vk10Features{};
    vk10Features.samplerAnisotropy = vk::True;

    vk::DeviceCreateInfo deviceCI{};
    deviceCI.pNext = vk13Features;
    deviceCI.queueCreateInfoCount = static_cast<u32>(queueCIs.size());
    deviceCI.pQueueCreateInfos = queueCIs.data();
    deviceCI.enabledExtensionCount = static_cast<u32>(deviceExtensions.size());
    deviceCI.ppEnabledExtensionNames = deviceExtensions.data();
    deviceCI.pEnabledFeatures = &vk10Features;

    device_ = vk::raii::Device{physicalDevice_, deviceCI};

    // Retrieve queues
    graphicsQueue_ = vk::raii::Queue{device_, queueFamilyIndices_.graphics.value(), 0};
    computeQueue_ = vk::raii::Queue{device_, queueFamilyIndices_.present.value(), 0};

    auto end = std::chrono::steady_clock::now();

    ::qlog(std::format("Logical device created in {} ms", ::elapsed(start, end, ::Time::Millis)),
           ::LogLevel::Info);
}
