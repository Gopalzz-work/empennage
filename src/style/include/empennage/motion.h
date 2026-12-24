/* Reduced motion. */

#ifndef EMPENNAGE_MOTION_H
#define EMPENNAGE_MOTION_H

#include <empennage/core.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum emp_motion {
    EMP_MOTION_SYSTEM = 0, /* The setting of the system. If the system has none, full motion. */
    EMP_MOTION_FULL,
    EMP_MOTION_REDUCED /* Each state change is immediate. */
} emp_motion_t;

/* Selects the motion of all windows until emp_stop. A transition that runs already goes to its end immediately. */
emp_result_t emp_motion_set(emp_motion_t motion);

#ifdef __cplusplus
}
#endif

#endif
