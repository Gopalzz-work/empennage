/* Start and stop of Empennage. */

#ifndef EMPENNAGE_CORE_H
#define EMPENNAGE_CORE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum emp_result {
    EMP_OK = 0,
    EMP_ERROR_ALREADY_STARTED,
    EMP_ERROR_NOT_STARTED,
    EMP_ERROR_OUT_OF_MEMORY
} emp_result_t;

/* Starts LVGL and Empennage. Call it before each other emp_ or lv_ function.
 * Returns EMP_ERROR_ALREADY_STARTED if Empennage or LVGL runs already. */
emp_result_t emp_start(void);

/* Stops Empennage and LVGL, and deletes all widgets. The app can then start Empennage again.
 * Returns EMP_ERROR_NOT_STARTED if Empennage does not run. */
emp_result_t emp_stop(void);

#ifdef __cplusplus
}
#endif

#endif
