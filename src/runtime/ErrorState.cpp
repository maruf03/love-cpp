/**
 * Copyright (c) 2006-2026 LOVE Development Team
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 **/

// LOVE
#include "ErrorState.h"

// SDL
#include <SDL3/SDL_log.h>

// C++
#include <mutex>

namespace love
{
namespace runtime
{

namespace
{

struct ThreadErrorLatch
{
	bool hasError = false;
	std::string message;
};

thread_local ThreadErrorLatch tlsErrorLatch;

std::mutex gCallbackMutex;
love_ErrorCallback gErrorCallback = nullptr;
void *gErrorUserdata = nullptr;

} // anonymous namespace

void ErrorState::setError(const char *message)
{
	tlsErrorLatch.hasError = true;
	tlsErrorLatch.message = message != nullptr ? message : "Unknown error";
	notifyErrorCallback(tlsErrorLatch.message.c_str());
}

void ErrorState::setError(const std::string &message)
{
	tlsErrorLatch.hasError = true;
	tlsErrorLatch.message = message;
	notifyErrorCallback(tlsErrorLatch.message.c_str());
}

const char *ErrorState::getError()
{
	if (!tlsErrorLatch.hasError)
		return nullptr;
	return tlsErrorLatch.message.c_str();
}

void ErrorState::clearError()
{
	tlsErrorLatch.hasError = false;
	tlsErrorLatch.message.clear();
}

void ErrorState::setErrorCallback(love_ErrorCallback cb, void *userdata)
{
	std::lock_guard<std::mutex> lock(gCallbackMutex);
	gErrorCallback = cb;
	gErrorUserdata = userdata;
}

void ErrorState::notifyErrorCallback(const char *message)
{
	love_ErrorCallback cb = nullptr;
	void *userdata = nullptr;
	{
		std::lock_guard<std::mutex> lock(gCallbackMutex);
		cb = gErrorCallback;
		userdata = gErrorUserdata;
	}
	if (cb != nullptr && message != nullptr)
		cb(message, userdata);
}

void ErrorState::notifyIfLatched()
{
	if (tlsErrorLatch.hasError)
		notifyErrorCallback(tlsErrorLatch.message.c_str());
}

void ErrorState::reportWarning(const char *message)
{
	if (message == nullptr)
		return;
	SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s", message);
	notifyErrorCallback(message);
}

} // runtime
} // love
