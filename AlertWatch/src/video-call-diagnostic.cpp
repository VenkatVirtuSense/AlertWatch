#include "video-call-diagnostic.h"
#include <iostream>
#include <QDebug>

namespace VideoCallDiagnositc{
	
QMap<int, QString> Debug::get_sink_list(){
	QProcess p;
	p.start("pactl", QStringList{"list", "sinks"});
	p.waitForFinished();

	QString line;
	int index = -1;
	QString name = "\tName: ";
	QMap<int, QString> output;

	while(p.canReadLine()){
		line = p.readLine();
		if(line.startsWith("Sink #")){
			index = line.mid(6, line.size() - 6 - 1).toInt();
		}
		if(line.startsWith(name)){
			output.insert(index, line.mid(name.size(), line.size() - name.size() - 1));
		}
	}
	return output;
}

QMap<int, QString> Debug::get_source_list(){
	QProcess p;
	p.start("pactl", QStringList{"list", "sources"});
	p.waitForFinished();

	QString line;
	int index = -1;
	QString name = "\tName: ";
	QMap<int, QString> output;

	while(p.canReadLine()){
		line = p.readLine();
		if(line.startsWith("Source #")){
			index = line.mid(8, line.size() - 8 - 1).toInt();
		}
		if(line.startsWith(name)){
			output.insert(index, line.mid(name.size(), line.size() - name.size() - 1));
		}
	}
	return output;
}

int Debug::parse_chromium_sink_input(){

	if(sink_output_read.load()){
		return -1;
	}

	sink_output_read.store(true);
	QString line;
	int index = -1;
	std::string output_sink = "\tSink: ";

	while(process_sink_inputs.canReadLine()){
		line = process_sink_inputs.readLine();
		
		if(line.startsWith("\tSink: ")){
			index = line.mid(output_sink.size(), line.size() - output_sink.size() - 1).toInt();
		}
		if(line.startsWith("\t\tapplication.name = \"Chromium\"")){
			return index;
		}
	}
	return -1;
}

int Debug::parse_chromium_source_output(){

	if(source_output_read.load()){
		return -1;
	}

	source_output_read.store(true);	
	
	QString line;
	int index = -1;
	std::string output_source = "\tSource: ";
	
	while(process_source_outputs.canReadLine()){
		line = process_source_outputs.readLine();
		
		if(line.startsWith("\tSource: ")){
			index = line.mid(output_source.size(), line.size() - output_source.size() - 1).toInt();
		}
		if(line.startsWith("\t\tapplication.name = \"Chromium input\"")){
			return index;
		}
	}
	return -1;
}

void Debug::run_sink_inputs(){
	process_sink_inputs.start("pactl", QStringList{"list", "sink-inputs"});
}

void Debug::run_source_outputs(){
	process_source_outputs.start("pactl", QStringList{"list", "source-outputs"});
}

QString  Debug::update(bool call_in_progress){

	if (!call_in_progress)
	{
		video_call_in_progress = false;
		return "";
	}

	if (!video_call_in_progress)
	{
		sinks = get_sink_list();
		sources = get_source_list();
		video_call_in_progress = true;
	}

	QString log_entry;

	DecisionOutput sink_process_decision = decide({process_sink_inputs.state() != QProcess::NotRunning,
												   process_sink_inputs.exitStatus(),
												   process_sink_inputs.canReadLine() && !sink_output_read.load()});

	switch (sink_process_decision)
	{
	case DecisionOutput::start:
		sink_output_read.store(false);
		run_sink_inputs();
		break;
	case DecisionOutput::parse_output:
	{

		int sink_idx = parse_chromium_sink_input();
		if (sinks.contains(sink_idx))
		{
			log_entry += QString("'speaker':'" + sinks[sink_idx] + "',");
		}
		else
		{
			log_entry += QString("'speaker': 'No speaker',");
		}
		process_sink_inputs.kill();
	}
	break;
	case DecisionOutput::nothing:
	default:
		break;
	}

	DecisionOutput source_process_decision = decide({process_source_outputs.state() != QProcess::NotRunning,
													 process_source_outputs.exitStatus(),
													 process_source_outputs.canReadLine()&& !source_output_read.load()});

	switch (source_process_decision)
	{
	case DecisionOutput::start:
		source_output_read.store(false);
		run_source_outputs();
		break;
	case DecisionOutput::parse_output:
	{
		int source_idx = parse_chromium_source_output();
		if (sources.contains(source_idx))
		{
			log_entry += QString("'microphone': '" + sources[source_idx] + "'");
		}
		else
		{
			log_entry += QString("'microphone': 'No microphone'");
		}
		process_source_outputs.kill();
	}
	break;
	case DecisionOutput::nothing:
	default:
		break;
	}

	return '{' + log_entry + '}';
}

DecisionOutput Debug::decide(const DecisionInput input) const
{
	if(input.is_running){
		return DecisionOutput::nothing;
	}
	
	if(input.exit_status == QProcess::ExitStatus::NormalExit && input.has_output_to_read){
		return DecisionOutput::parse_output;
	}

	return DecisionOutput::start;
}

};