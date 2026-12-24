/* The code rule checks include this file before each source file.
 * Empennage calls Vulkan through function pointers, and clang-tidy does not check such calls.
 * With this attribute, Clang reports each ignored VkResult. */
#pragma clang system_header
typedef enum __attribute__((warn_unused_result)) VkResult VkResult;
