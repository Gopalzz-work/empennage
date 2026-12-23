#include <emp_internal/gpu.h>

emp_result_t emp_gpu_pipeline_create(const emp_gpu_pipeline_desc_t *desc, emp_gpu_pipeline_t **pipeline)
{
    (void)desc;
    *pipeline = NULL;
    return EMP_ERROR_NOT_SUPPORTED;
}

void emp_gpu_pipeline_destroy(emp_gpu_pipeline_t *pipeline)
{
    (void)pipeline;
}
