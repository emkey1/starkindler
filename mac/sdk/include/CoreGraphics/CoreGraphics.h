#pragma once
#include <Foundation/Foundation.h>
typedef int32_t CGError; typedef uint32_t boolean_t_cg;
extern "C" CGError CGAssociateMouseAndMouseCursorPosition(uint32_t connected);
extern "C" CGError CGWarpMouseCursorPosition(CGPoint p);
