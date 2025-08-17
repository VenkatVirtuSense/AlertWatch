#include "picosha2.h"

#include <iostream>
#include <stdint.h>
#include <string>
#include <vector>

using namespace picosha2;
using namespace std;

// Read 

int main () {
	// Tar block size
	
	const uint64_t BLOCK_SIZE = 512;
	
	// Buffer to store each block in
	
	vector <uint8_t> buffer;
	buffer.resize (512);
	
	uint64_t total_bytes = 0;
	
	while (true) {
		cin.read ((char *)buffer.data (), BLOCK_SIZE);
		
		const auto bytes_read = cin.gcount ();
		
		total_bytes += bytes_read;
		
		if (bytes_read == BLOCK_SIZE) {
			cout << hash256_hex_string (buffer) << endl;
		}
		else {
			buffer.resize (bytes_read);
			cout << hash256_hex_string (buffer) << endl;
			break;
		}
	}
	
	cerr << "Read " << total_bytes << " bytes" << endl;
	
	return 0;
}
