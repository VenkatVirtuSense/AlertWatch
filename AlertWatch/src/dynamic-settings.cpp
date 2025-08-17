#include "dynamic-settings.h"

#include <string>

#include <QDebug>
#include <QDomDocument>

using namespace std;

DynamicSettings::DynamicSettings ()
	: Risk ("high"),
	  ViolentType ("no_type"),
	  Volume (),
	  Language (),
	  run_video_loopback (false),
	  using_websocket (false),
	  enable_monitoring (false),
	  Opaque () {
}

void add_xml_tag (
	QDomNode & root, 
	const QString & name, 
	const QString & value
) {
	auto doc = root.ownerDocument ();
	auto text = doc.createTextNode (value);
	auto child = doc.createElement (name);
	
	child.appendChild (text);
	root.appendChild (child);
}

void add_xml_tag (
	QDomNode & root, 
	const QString & name, 
	const optional <QString> & value_opt
) {
	if (const auto value_iter = value_opt) {
		add_xml_tag (root, name, *value_iter);
	}
}

QDomNode get_first_element_with_name (QDomDocument & doc, QString name) {
	auto node_list = doc.elementsByTagName (name);
	if (node_list.isEmpty ()) {
		throw string ("Unreachable XML error in DynamicSettings");
	}
	
	return node_list.at (0);
}

QString DynamicSettings::to_string () const {
	QDomDocument doc;
	// doc.setContent (QString ("<settings><DynamicSettings><Opaque></Opaque></DynamicSettings></settings>"));
	doc.setContent (QString ("<settings><DynamicSettings></DynamicSettings></settings>"));

	auto root = get_first_element_with_name (doc, "DynamicSettings");
	
	{
		add_xml_tag (root, "room_no", RoomNo);
		add_xml_tag (root, "riskLevel", Risk);
		add_xml_tag (root, "violentType", ViolentType);
		
		add_xml_tag (root, "volume", Volume);
		add_xml_tag (root, "language_code", Language);
		add_xml_tag (root, "run_video_loopback", QString (run_video_loopback ? "true" : "false"));
        add_xml_tag (root, "using_websocket", QString (using_websocket ? "true" : "false"));
		add_xml_tag (root, "enable_monitoring", QString (enable_monitoring ? "true" : "false"));
		/* Uncomment this if testing with the mock server, keeo commented if testing with actual server
		add_xml_tag (
			root,
			"dynamicEnablePI",
			QString (dynamicEnablePI.has_value () && dynamicEnablePI.value () ? "true" : "false"));
		add_xml_tag (root, "pressure_injury_alert", pressure_injury_alert);
		*/
		// }

		// auto opaque_node = get_first_element_with_name (doc, "Opaque");

		// {
		for (const auto & kvp: Opaque) {
			// add_xml_tag (opaque_node, kvp.key, kvp.value);
			add_xml_tag (root, kvp.key, kvp.value);
		}
	}
	
	return doc.toString ();
}
