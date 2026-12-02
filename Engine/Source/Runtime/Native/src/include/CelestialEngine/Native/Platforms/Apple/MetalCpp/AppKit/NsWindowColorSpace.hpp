//
// Module: CelestialEngine/Engine/Source/Runtime/Native/Apple/MetalCpp/AppKit
// File: NsWindowColorSpace.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#pragma once

#ifndef CE_NATIVE_APPLE_METALCPP_APPKIT_NSWINDOWCOLORSPACE_HPP
#define CE_NATIVE_APPLE_METALCPP_APPKIT_NSWINDOWCOLORSPACE_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"

#include <AppKit/AppKit.hpp>


namespace CE::Native {

/**
 * @brief Tells macOS that the pixels of a window are sRGB, so it converts them for the display they land on
 * @param window The window to tag
 * @details Without it the window's pixels go to the display untouched and mean whatever that display's own primaries
 *			are: the same (0, 1, 0) is a different green on a wide-gamut panel than on an sRGB one. Tagged, macOS
 *			colour-matches them like every other app's content. A CAMetalLayer carries its own colour space (MTKView
 *			sets sRGB); an OpenGL view has none, and this is what gives it one.
 *
 *			metal-cpp's NS::Window has no colorSpace, so the message is sent through the Objective-C runtime.
 */
CE_APPLE_API void SetSrgbColorSpace(NS::Window& window);

}

#endif //CE_NATIVE_APPLE_METALCPP_APPKIT_NSWINDOWCOLORSPACE_HPP
