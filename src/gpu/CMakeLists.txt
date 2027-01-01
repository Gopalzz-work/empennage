emp_add_module(gpu
  SOURCES
    emp_gpu_device.c
    emp_gpu_frame.c
    emp_gpu_functions.c
    emp_gpu_heap.c
    emp_gpu_image.c
    emp_gpu_memory.c
    emp_gpu_memory_type.c
    emp_gpu_messages.c
    emp_gpu_pipeline.c
    emp_gpu_pipeline_cache.c
    emp_gpu_queue.c
    emp_gpu_texture.c
    emp_gpu_upload.c
    emp_gpu_window.c
  DEPENDS core platform
  LIBRARIES lvgl::lvgl Vulkan::Headers)
