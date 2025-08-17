#include "tester/qstring-conversions.h"

using namespace std;

string to_std_string (const QString & s) {
	return s.toUtf8 ().toStdString ();
}

QString to_qstring (const string & s) {
	return QString::fromUtf8 (QByteArray::fromStdString (s));
}
