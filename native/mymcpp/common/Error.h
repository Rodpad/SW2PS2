// SPDX-FileCopyrightText: 2025-2026 SternXD
// SPDX-License-Identifier: GPL-3.0+

#pragma once

#include <string>

class MyMcError
{
public:
	MyMcError() = default;
	MyMcError(const MyMcError& other) = default;
	MyMcError(MyMcError&& other) = default;
	~MyMcError() = default;

	MyMcError& operator=(const MyMcError& other) = default;
	MyMcError& operator=(MyMcError&& other) = default;

	bool IsValid() const { return !m_description.empty(); }
	const std::string& GetDescription() const { return m_description; }

	void Clear();

	bool Fail(std::string message);
	bool Assign(const MyMcError& other);
	bool Assign(std::string message);

	static MyMcError CreateString(std::string description);
	static bool Fail(MyMcError* errptr, std::string message);

private:
	void setDescription(std::string description);

	std::string m_description;
};
