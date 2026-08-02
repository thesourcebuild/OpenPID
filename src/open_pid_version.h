/**
 * @file open_pid_version.h
 * @brief Version information for the OpenPID Library.
 *
 * AUTO-GENERATED — do not edit manually.
 * Source: version file + git describe
 *
 * Defines the library version as individual numeric components, as a packed
 * 32-bit word, and as a human-readable string.
 *
 * @author Muhammad Hassaan Shah
 *
 * @copyright Copyright (c) 2026 Muhammad Hassaan Shah. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef OPEN_PID_VERSION_H
#define OPEN_PID_VERSION_H

/* C++ detection */
#ifdef __cplusplus
extern "C" {
#endif

/*=======================================================================================
 * Includes
 *=======================================================================================*/

/* No public includes required. */

/*=======================================================================================
 * Public Defines
 *=======================================================================================*/

/** @defgroup OPEN_PID_Version_Defines Version Defines
 *  @{
 */

/** @brief Major version number. Incremented on breaking API changes. */
#define OPEN_PID_VERSION_MAJOR 0

/** @brief Minor version number. Incremented on backward-compatible additions. */
#define OPEN_PID_VERSION_MINOR 1

/** @brief Revision / patch number. Incremented on bug-fix releases. */
#define OPEN_PID_VERSION_REVISION 1

/**
 * @brief Packed version word: 0x00MMmmrr (major, minor, revision).
 *
 * Useful for compile-time comparisons:
 * @code
 *   #if OPEN_PID_VERSION >= 0x00010000
 * @endcode
 */
#define OPEN_PID_VERSION ((OPEN_PID_VERSION_MAJOR << 16) | (OPEN_PID_VERSION_MINOR << 8) | OPEN_PID_VERSION_REVISION)

/** @} */

/*=======================================================================================
 * Public Macros
 *=======================================================================================*/

/** @defgroup OPEN_PID_Version_Macros Version Macros
 *  @{
 */

/**
 * @brief Stringify helper (step 1 of 2).
 * @param v Token to convert to a string literal.
 */
#define OPEN_PID_VERSION_STR(v) #v

/**
 * @brief Expand-then-stringify helper (step 2 of 2).
 * @param v Token to expand before stringification.
 */
#define OPEN_PID_VERSION_XSTR(v) OPEN_PID_VERSION_STR(v)

/**
 * @brief Human-readable version string, for example @c "f0cc25f-dirty".
 *
 * Built from the individual numeric components via the stringify helpers.
 */
#define OPEN_PID_VERSION_STRING                                                                         \
  OPEN_PID_VERSION_XSTR(OPEN_PID_VERSION_MAJOR)                                                           \
  "." OPEN_PID_VERSION_XSTR(OPEN_PID_VERSION_MINOR) "." OPEN_PID_VERSION_XSTR(OPEN_PID_VERSION_REVISION)

/** @} */

/*=======================================================================================
 * Public Types
 *=======================================================================================*/

/** @defgroup OPEN_PID_Version_Types Version Types
 *  @{
 */

/* No public types declared in this header. */

/** @} */

/*=======================================================================================
 * External Data Variables
 *=======================================================================================*/

/** @defgroup OPEN_PID_Version_ExternVars Version External Variables
 *  @{
 */

/* No public external data variables. */

/** @} */

/*=======================================================================================
 * Public Function Prototypes
 *=======================================================================================*/

/** @defgroup OPEN_PID_Version_Functions Version Public Functions
 *  @{
 */

/* No public functions declared in this header. */

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* OPEN_PID_VERSION_H */

/*################################### END OF FILE ######################################*/
