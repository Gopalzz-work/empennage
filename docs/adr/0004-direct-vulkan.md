# Direct Vulkan, not the SDL3 GPU API

The Empennage renderer calls Vulkan 1.3 directly. SDL3 opens the window and creates the Vulkan surface, but it draws nothing. Direct Vulkan gives full control, and it has dual-source blending, which subpixel text needs. The SDL3 GPU API does not have that feature.

## Considered Options

- **Vulkan through the SDL3 GPU API**: much less code to maintain. Rejected because it has no dual-source blending and no import of external GPU memory.
- **LVGL's NanoVG renderer on OpenGL**: rejected because it is a general vector engine and does not use Vulkan.

## Consequences

- We write and test the swapchain, synchronization and GPU memory code. The memory code is our own, because Vulkan Memory Allocator needs a C++ compiler.
- A PC without Vulkan 1.3 uses the LVGL software renderer.
