/* The version of Empennage. docs/versioning.md has the rules for a new version. */

#ifndef EMPENNAGE_VERSION_H
#define EMPENNAGE_VERSION_H

#ifdef __cplusplus
extern "C" {
#endif

/* The version of the headers. CMake reads these three lines. */
#define EMP_VERSION_MAJOR 0
#define EMP_VERSION_MINOR 1
#define EMP_VERSION_PATCH 0

/* One number for a comparison: #if EMP_VERSION >= EMP_VERSION_NUMBER(1, 2, 0) */
#define EMP_VERSION_NUMBER(major, minor, patch) ((major) * 1000000 + (minor) * 1000 + (patch))
#define EMP_VERSION EMP_VERSION_NUMBER(EMP_VERSION_MAJOR, EMP_VERSION_MINOR, EMP_VERSION_PATCH)

/* Returns EMP_VERSION of the library. It is different from the macro if the app uses the headers of a different version.
 * Each thread can call it, also before emp_start. */
int emp_version(void);

#ifdef __cplusplus
}
#endif

#endif
