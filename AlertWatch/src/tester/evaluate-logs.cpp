#include "tester/evaluate-logs.h"

#include <iostream>
#include <sstream>
#include <vector>

#include <QtGlobal>

#include "tester/config.h"
#include "tester/hash-repo.h"
#include "tester/curl-log-reading.h"
#include "tester/qstring-conversions.h"

namespace AlertTester {

using namespace std;

// Syncs the curl and timing logs for a single test run

LogParseResult sync_curl_requests (const string & curlLogFn, const string & timingLogFn) {
	return sync_curl_requests (to_qstring (curlLogFn), to_qstring (timingLogFn));
}

LogParseResult sync_curl_requests (const TestOutputs & o) {
	return sync_curl_requests (o.curl_log.filename (), o.timing_log.filename ());
}

CurlLogResult::CurlLogResult () {
	//
}

bool CurlLogResult::passed () const {
	// Fail the evaluation if we found any fatal issues
	
	for (const auto & issue: issues) {
		switch (issue.type) {
			case ELogIssueType::Missing:
			case ELogIssueType::Unexpected:
				return false;
			default:
				break;
		}
	}
	
	return true;
}

void CurlLogResult::print (ostream & os) const {
	const int64_t time_diff_thresh = 500;
	
	for (const auto & issue: issues) {
		switch (issue.type) {
			case ELogIssueType::Missing:
				os << "Expected #" 
				<< issue.expected_i << " " << issue.action 
				<< " is missing" << endl;
				break;
				
			case ELogIssueType::Unexpected:
				os << "Actual #" 
				<< issue.actual_i << " " << issue.action 
				<< " was unexpected" << endl;
				break;
				
			case ELogIssueType::Matches:
				os << "Expected #"
				<< issue.expected_i << " " << issue.action
				<< " matches actual #" << issue.actual_i;
				
				if (issue.time_diff > time_diff_thresh) {
					os << " (Time diff " << issue.time_diff << " ms)";
				}
				
				os << endl;
				break;
		}
	}
}

// Evaluates a new test run based on a known-good test run

CurlLogResult evaluate_logs (
	const TestOutputs & expected_files, 
	const TestOutputs & actual_files
) {
	return evaluate_logs (expected_files, actual_files, 0);
}

CurlLogResult evaluate_logs (
	const TestOutputs & expected_files, 
	const TestOutputs & actual_files,
	int64_t skip
) {
	const auto actual_result = sync_curl_requests (actual_files);
	const auto expected_result = sync_curl_requests (expected_files);
	
	const auto & actual_list = actual_result.requests;
	const auto & expected_list = expected_result.requests;
	
	// Claimed is only for actual events, not expected ones
	
	vector <bool> claimed;
	claimed.resize (actual_list.size ());
	Q_ASSERT (claimed [0] == false);
	
	const int64_t unrelated_thresh = 30 * 1000;
	
	CurlLogResult result;
	
	for (uint32_t expected_i = 0; expected_i < expected_list.size (); expected_i++) {
		const auto & expected = expected_list [expected_i];
		
		//cerr << expected.action << endl;
		
		if (expected.should_ignore ()) {
			continue;
		}
		
		int last_claimed = -1;
		
		for (int i = (int)actual_list.size () - 1; i >= 0; i--) {
			if (claimed [i] && actual_list [i].action == expected.action) {
				last_claimed = i;
				break;
			}
		}
		
		bool found_any_candidates = false;
		
		// Actual event that best matches expected_i
		
		int32_t best_i = 0;
		int64_t best_diff = 0;
		
		for (uint32_t i = last_claimed + 1; i < actual_list.size (); i++) {
			const auto & actual = actual_list [i];
			const auto time_diff_us = CurlRequest::time_diff (expected, actual) + skip;
			
			// Don't match monitoring events
			if (actual.should_ignore ())
			{
				continue;
			}
			
			if (
				! claimed [i] && 
				actual.action == expected.action && 
				qAbs (time_diff_us) <= unrelated_thresh
			) {
				if (! found_any_candidates || qAbs (time_diff_us) < qAbs (best_diff)) {
					found_any_candidates = true;
					best_i = i;
					best_diff = time_diff_us;
				}
			}
		}
		
		// This is ugly in a certain way and elegant in another way
		const auto exp_str = ((stringstream *)&(stringstream () << "Expected #" << expected_i << " " << expected.action))->str ();
		
		if (! found_any_candidates) {
			CurlLogIssue issue;
			
			issue.type = ELogIssueType::Missing;
			issue.action = expected.action;
			issue.actual_i = -1;
			issue.expected_i = expected_i;
			issue.time_diff = 0;
			
			result.issues.push_back (issue);
		}
		else {
			claimed [best_i] = true;
			
			CurlLogIssue issue;
			
			issue.type = ELogIssueType::Matches;
			issue.action = expected.action;
			issue.actual_i = best_i;
			issue.expected_i = expected_i;
			issue.time_diff = best_diff;
			
			result.issues.push_back (issue);
		}
	}
	
	for (uint32_t i = 0; i < actual_list.size (); i++) {
		if (! claimed [i]) {
			const auto & actual = actual_list [i];
			
			if (actual.should_ignore ()) {
				continue;
			}
			
			CurlLogIssue issue;
			
			issue.type = ELogIssueType::Unexpected;
			issue.action = actual.action;
			issue.actual_i = i;
			issue.time_diff = 0;
			
			result.issues.push_back (issue);
		}
	}
	
	return result;
}

}
