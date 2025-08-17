#include "tester/xml-merge.h"

#include <fstream>
#include <iostream>
#include <string>
#include <queue>
#include <vector>

#include <QtXml>

#include "tester/read-file.h"

namespace AlertTester {

using namespace std;

// Based on merge_dom from the config signing proxy

QHash <QString, QDomElement> get_child_map (const QDomElement & e) 
{
	QHash <QString, QDomElement> children;
	
	const auto l = e.childNodes ();
	for (int i = 0; i < l.size (); i++) {
		auto child = l.at (i);
		if (child.isElement ()) {
			const auto e = child.toElement ();
			children.insert (e.tagName (), e);
		}
	}
	
	return children;
}

QDomElement merge_dom (QDomDocument & result_dom, const QDomElement & base_dom, const QDomElement & override_dom)
{
	if (base_dom.tagName () != override_dom.tagName ()) {
		throw logic_error ("Element names don't match.");
	}
	
	const auto base_children = get_child_map (base_dom);
	const auto override_children = get_child_map (override_dom);
	
	const bool base_text_only = base_children.empty ();
	const bool override_text_only = override_children.empty ();
	
	if (base_text_only && override_text_only) {
		//qDebug() << "Overriding text for" << base_dom.tagName ();
		return result_dom.importNode (override_dom, true).toElement ();
	}
	else if (override_text_only) {
		//qDebug() << "Leaf node can't override non-leaf node";
		return result_dom.importNode (base_dom, true).toElement ();
	}
	
	QSet <QString> names_set;
	for (const auto name: base_children.keys ()) {
		names_set.insert (name);
	}
	for (const auto name: override_children.keys ()) {
		names_set.insert (name);
	}
	
	QVector <QString> names_list;
	for (const auto name: names_set) {
		names_list.push_back (name);
		//qDebug() << name;
	}
	std::sort (names_list.begin (), names_list.end ());
	
	QDomElement result = result_dom.createElement (base_dom.tagName ());
	
	for (const auto name: names_list) {
		if (base_children.contains (name)) {
			if (override_children.contains (name)) {
				//qDebug() << "Recursing for" << name;
				const auto n = merge_dom (result_dom, base_children [name], override_children [name]);
				result.appendChild (n);
			}
			else {
				//qDebug() << "Using base for" << name;
				const auto n = result_dom.importNode (base_children [name], true);
				result.appendChild (n);
			}
		}
		else {
			if (override_children.contains (name)) {
				//qDebug() << "Using override for" << name;
				const auto n = result_dom.importNode (override_children [name], true);
				result.appendChild (n);
			}
			else {
				// Impossible
				throw logic_error ("Got a name from nowhere");
			}
		}
	}
	
	return result;
}

string merge_xml_files (const string & base_path, const string & override_path)
{
	const string base_s = string_from_file (base_path);
	const string override_s = string_from_file (override_path);
	
	/*
	cerr << base_path << endl;
	cerr << base_s << endl;
	cerr << override_path << endl;
	cerr << override_s << endl;
	*/
	const QByteArray bottom (base_s.c_str (), base_s.size ());
	const QByteArray top (override_s.c_str (), override_s.size ());
	
	QDomDocument top_doc;
	QDomDocument bottom_doc;
	
	top_doc.setContent (top, false);
	bottom_doc.setContent (bottom, false);
	
	QDomDocument merged_doc;
	const auto merged_root = merge_dom (merged_doc, bottom_doc.documentElement (), top_doc.documentElement ());
	merged_doc.appendChild (merged_root);
	const auto result = merged_doc.toByteArray ().toStdString ();
	
	//cerr << result << endl;
	
	return result;
}

int test_xml_merge () {
	const QByteArray top ("<settings><GeneralSetting><cameraUpsideDown>true</cameraUpsideDown></GeneralSetting></settings>");
	const QByteArray bottom ("<settings><GeneralSetting><cameraUpsideDown>false</cameraUpsideDown></GeneralSetting><ChairCalibratorSettings><enable_marker_based_calibration>false</enable_marker_based_calibration></ChairCalibratorSettings></settings>");
	
	QDomDocument top_doc;
	QDomDocument bottom_doc;
	
	top_doc.setContent (top, false);
	bottom_doc.setContent (bottom, false);
	
	QDomDocument merged_doc;
	const auto merged_root = merge_dom (merged_doc, bottom_doc.documentElement (), top_doc.documentElement ());
	merged_doc.appendChild (merged_root);
	const auto output = merged_doc.toByteArray ().toStdString ();
	
	cout << output << endl;
	
	return 0;
}

}
