#pragma once

#include <string>

#include <QString>

std::string to_std_string (const QString & s);

QString to_qstring (const std::string & s);
