// SPDX-FileCopyrightText: 2025-2026 SternXD
// SPDX-License-Identifier: GPL-3.0+

#include "Error.h"
#include "Logger.h"

void MyMcError::Clear()
{
	m_description.clear();
}

void MyMcError::setDescription(std::string description)
{
	m_description = std::move(description);
}

bool MyMcError::Fail(std::string message)
{
	setDescription(std::move(message));
	Logger::error("{}", m_description);
	return false;
}

bool MyMcError::Assign(const MyMcError& other)
{
	m_description = other.m_description;
	return false;
}

bool MyMcError::Assign(std::string message)
{
	setDescription(std::move(message));
	return false;
}

MyMcError MyMcError::CreateString(std::string description)
{
	MyMcError ret;
	ret.setDescription(std::move(description));
	return ret;
}

bool MyMcError::Fail(MyMcError* errptr, std::string message)
{
	if (errptr)
		return errptr->Fail(std::move(message));
	Logger::error("{}", message);
	return false;
}
