emp_add_module(gpu
  SOURCES
    emp_gpu_device.c
    emp_gpu_frame.c
    emp_gpu_heap.c
    emp_gpu_pipeline.c
    emp_gpu_texture.c
  DEPENDS core platform
  LIBRARIES lvgl::lvgl Vulkan::Headers)
