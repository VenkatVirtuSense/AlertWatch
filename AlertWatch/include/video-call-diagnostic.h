#pragma once
#include <QProcess>
#include <QMap>
#include <QAtomicInteger>

namespace VideoCallDiagnositc
{
	struct DecisionInput{
		bool is_running;
		QProcess::ExitStatus exit_status;
		bool has_output_to_read;
	};

	enum DecisionOutput{
		start,
		nothing,
		parse_output
	};

	class Debug{
	public:
		QString update(bool call_in_progress);

	private:

		QProcess process_sink_inputs;
		QProcess process_source_outputs;

		QAtomicInteger<bool> sink_output_read = true;
		QAtomicInteger<bool> source_output_read = true;


		QMap<int, QString> get_sink_list();
		QMap<int, QString> get_source_list();

		int parse_chromium_sink_input();
		int parse_chromium_source_output();
		void run_sink_inputs();
		void run_source_outputs();


		DecisionOutput decide(const DecisionInput input) const;

		QMap<int, QString> sinks;
		QMap<int, QString> sources;
		bool video_call_in_progress = false;
		bool chromium_is_running = false; 

	};
}