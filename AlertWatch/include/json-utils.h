#pragma once

#include <string>

#include <QString>

#include "json.hpp"

bool readString (const nlohmann::json & j, const std::string & key, QString & output);
bool readStdString (const nlohmann::json & j, const std::string & key, std::string & output);
bool readI32 (const nlohmann::json & j, const std::string & key, int32_t & output);
bool readBool (const nlohmann::json & j, const std::string & key, bool & output);
