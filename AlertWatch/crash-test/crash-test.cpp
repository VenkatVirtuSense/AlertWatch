#include <fstream>
#include <iostream>

using namespace std;

int main () {
	ofstream f;
	f.open ("crash.txt", ofstream::binary);
	
	for (int i = 0; i < 1000; i++) {
		f << "Status: " << i << '\n';
		f << "End." << '\n';
		f.seekp (0);
	}
	
	int * bad_ptr = nullptr;
	cout << "This should crash: " << bad_ptr [0] << endl;
}
