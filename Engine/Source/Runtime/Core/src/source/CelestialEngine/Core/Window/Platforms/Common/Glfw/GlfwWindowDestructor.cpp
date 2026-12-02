//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Window/Platforms/Common/Glfw
// File: GlfwWindowDestructor.cpp
// Created by: Catalin Chirosca
// Created: 2026-02-19
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include "CelestialEngine/Core/Window/Platforms/Common/Glfw/GlfwWindowDestructor.hpp"

#include <GLFW/glfw3.h>


namespace CE::Core {

void GlfwWindowDestructor::operator () (GLFWwindow* window) const {
	if (window) [[likely]]
		glfwDestroyWindow(window);
}

}
