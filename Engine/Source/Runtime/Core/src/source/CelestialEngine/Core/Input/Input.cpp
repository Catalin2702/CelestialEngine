//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Input
// File: Input.cpp
// Created by: Catalin Chirosca
// Created: 2026-07-22
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include "CelestialEngine/Core/Input/Input.hpp"

#include <cassert>


namespace CE::Core {

Input* Input::_instance = nullptr;

void Input::Init() {
	if (_instance) [[unlikely]]
		return;

	_instance = new Input();
}

void Input::Shutdown() {
	if (not _instance) [[unlikely]]
		return;

	delete _instance;
	_instance = nullptr;
}

Input& Input::Get() {
	assert(_instance and "Input::Get: Input system not initialized! Call Input::Init() before using.");
	return *_instance;
}

bool Input::IsKeyPressed(const Types::KeyboardKeyCode keyCode) {
	return _instance->_state.IsKeyDown(keyCode);
}

bool Input::IsKeyJustPressed(const Types::KeyboardKeyCode keyCode) {
	return _instance->_state.IsKeyJustPressed(keyCode);
}

bool Input::IsKeyJustReleased(const Types::KeyboardKeyCode keyCode) {
	return _instance->_state.IsKeyJustReleased(keyCode);
}

bool Input::AreKeysPressed(std::span<const Types::KeyboardKeyCode> keys) {
	return _instance->_state.AreKeysDown(keys);
}

bool Input::IsShortcutJustPressed(std::span<const Types::KeyboardKeyCode> keys) {
	return _instance->_state.IsShortcutJustPressed(keys);
}

bool Input::IsMouseButtonPressed(const Types::MouseButtonCode buttonCode) {
	return _instance->_state.IsMouseButtonDown(buttonCode);
}

bool Input::IsMouseButtonJustPressed(const Types::MouseButtonCode buttonCode) {
	return _instance->_state.IsMouseButtonJustPressed(buttonCode);
}

bool Input::IsMouseButtonJustReleased(const Types::MouseButtonCode buttonCode) {
	return _instance->_state.IsMouseButtonJustReleased(buttonCode);
}

f32 Input::GetMouseX() {
	return _instance->_state.GetMouseX();
}

f32 Input::GetMouseY() {
	return _instance->_state.GetMouseY();
}

std::pair<f32, f32> Input::GetMouseXY() {
	return _instance->_state.GetMouseXY();
}

f32 Input::GetMouseDeltaX() {
	return _instance->_state.GetMouseDeltaX();
}

f32 Input::GetMouseDeltaY() {
	return _instance->_state.GetMouseDeltaY();
}

std::pair<f32, f32> Input::GetMouseDeltaXY() {
	return _instance->_state.GetMouseDeltaXY();
}

f32 Input::GetScrollDeltaX() {
	return _instance->_state.GetScrollDeltaX();
}

f32 Input::GetScrollDeltaY() {
	return _instance->_state.GetScrollDeltaY();
}

Types::CursorMode Input::GetCursorMode() {
	return _instance->_state.GetCursorMode();
}

void Input::SetCursorMode(Types::CursorMode mode) {
	_instance->_state.SetCursorMode(mode);
}

void Input::BindWindow(I_Window* window) {
	_instance->_state.BindWindow(window);
}

void Input::EndFrame() {
	_instance->_state.EndFrame();
}

}
