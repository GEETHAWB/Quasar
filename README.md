# Quasar
Quasar is a ray-traced rendering engine built with modern Vulkan and modern C++ in attempt for me to get better with this damn language 

## Building
The project is built with CMake however I've created a Makefile with specific commands to make compilation and running easier. 
Common commands include: "run", "clean", "shaderc", and "build".
This project also primarily uses the Ninja build system due to its incredible build speeds.

## AI
AI has been used for research but the code and logic was handcrafted by me

## Libraries
This project (unlike previous attempts) will actually use libraries to make the Vulkan loading and allocation processes easier.
By this, I mean that I'll be using libraries like GLM, SDL2, and the Vulkan Memory Allocator to make this project actually feasable. In the future I might write my own math library though because GLM's compilation times are abhorrent.

## Tracy
I've implemented Tracy into the engine for GPU / CPU profiling 

## Roadmap
The next step is getting glTF model loading operational, which is gonna suck. After that it's probably gonna be ray-tracing. After that, we'll see :)
