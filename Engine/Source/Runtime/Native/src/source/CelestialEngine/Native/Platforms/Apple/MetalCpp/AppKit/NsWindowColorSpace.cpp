//
// Module: CelestialEngine/Engine/Source/Runtime/Native/Apple/MetalCpp/AppKit
// File: NsWindowColorSpace.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include "CelestialEngine/Native/Platforms/Apple/MetalCpp/AppKit/NsWindowColorSpace.hpp"

#include <objc/message.h>
#include <objc/runtime.h>


namespace CE::Native {

void SetSrgbColorSpace(NS::Window& window) {
	// [window setColorSpace:[NSColorSpace sRGBColorSpace]]. objc_msgSend is cast to the exact signature of each call:
	// called through its variadic declaration, the arguments would be passed the wrong way on arm64.
	const auto send = reinterpret_cast<id (*)(id, SEL)>(objc_msgSend);
	const auto sendWithObject = reinterpret_cast<void (*)(id, SEL ,id)>(objc_msgSend);

	const id srgbColorSpace = send(reinterpret_cast<id>(objc_lookUpClass("NSColorSpace")), sel_registerName("sRGBColorSpace"));
	sendWithObject(reinterpret_cast<id>(&window), sel_registerName("setColorSpace:"), srgbColorSpace);
}

}
