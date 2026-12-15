/**
 * @file status.hpp
 * @brief Common return code for every hardware-layer API call.
 *
 * Rule: no API call blocks forever and every failure is reported with one of
 * these values, never silently ignored.
 */
#ifndef FOUNDATION_STATUS_HPP
#define FOUNDATION_STATUS_HPP

#include <stdint.h>

enum status_t : int8_t
    {
    STATUS_OK = 0,
    STATUS_ERROR,           // generic failure
    STATUS_INVALID_ARG,     // null pointer, out of range, wrong trigger...
    STATUS_BUSY,            // resource in use
    STATUS_TIMEOUT,         // waited and nothing happened
    STATUS_FULL,            // queue or list is full
    STATUS_EMPTY,           // nothing to read
    STATUS_NOT_READY,       // module not started yet, or no valid data yet
    STATUS_NO_DEVICE        // device did not answer
    };

#endif /* FOUNDATION_STATUS_HPP */
