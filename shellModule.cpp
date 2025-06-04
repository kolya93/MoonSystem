#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cctype> // For isspace()
#include <stack>
#include <sstream>
#include <unistd.h>  // for sleep()
#include <cstdlib>  // for system()
#include <filesystem>
#include <map>
using namespace std;
namespace fs = std::filesystem;

class Executable {
public:
	string name;
	vector<string> permissions;
	std::map<string, bool> hardware_permissions; 

	Executable(string name) {
		this->name = name;
		hardware_permissions = {
			{"monitor", false},
			{"camera", false},
			{"microphone", false},
			{"speaker", false},
			{"headphonejack", false},
			{"keyboard", false},
			{"trackpad", false},
			{"network", false},
			{"gps", false}
		};
	}

	Executable() {

	}
	/*bool monitor;
	bool camera;
	bool microphone;
	bool speaker;
	bool headphonejack;
	bool keyboard;
	bool trackpad;
	bool network;
	bool gps;*/
};

string rootPath;
string cwd;
vector<Executable*> executables;

bool monitor = true;
bool camera = true;
bool microphone = true;
bool speaker = true;
bool headphonejack = true;
bool keyboard = true;
bool trackpad = true;
bool network = true;
bool gps = true;




//this function sets `cwd` to the current working directory, starting from /home.dir
void updateCWD() {
	cwd = std::filesystem::current_path().string();

	string dir;
	for (size_t i=rootPath.size(); i<cwd.size(); ++i) 
		dir += cwd[i];

	cwd = dir;
}

//this function just splits `command` into a vector `splitCommand` containing all the substrings of `command` separated by a space. So if `command` = "hello world", splitCommand will be {"hello", "world"}
//if `command` has spaces at the start or end then it'll print an error and do nothing
void split(const string& command, vector<string>& splitCommand) {
	string temp;

	//shave
	if (command[0] == ' ' || command[command.size() - 1] == ' ') {
		cout << "No spaces at the start or end of command allowed." << endl;
		return;
	}


	for (size_t i=0; i<command.size(); ++i) {
		if (i == command.size() - 1) {
			temp += command[i];
			splitCommand.push_back(temp);
			break;
		}
		if (command[i] == ' ' && temp.size() != 0) {
			splitCommand.push_back(temp);
			temp.clear();
			continue;
		}
		if (command[i] == ' ' && temp.size() == 0) {
			continue;
		}

		temp += command[i];
	}
}


//this functions splits `str` into a vector containing all substrings of `str` separated by the character `c`. So if `str` = "hello-world" and `c` = "-" then it'll return the vector {"hello", "world"}
vector<string> splitStringByChar(const string& str, char c) {
    vector<string> result;
    stringstream ss(str);
    string token;

    // Split the string by commas
    while (getline(ss, token, c)) {
        result.push_back(token);
    }

    return result;
}

//returns true if s contains "/", false otherwise
bool hasSlash(string& s) {
	for (size_t i=0; i<s.size(); ++i) {
		if (s[i] == '/')
			return true;
	}
	return false;
}

//returns true if s contains "..", false otherwise
bool containsDotDot(string& s) {
	return (s.find("..") != string::npos);
}

//returns true if `exeName` is the name of a file in the current working directory and ends in `.exe` (all executables must end in `.exe`), false otherwise.
bool isExecutable(string& exeName) {
	vector<string> fileNames;

	// Iterate over the current directory (".")
    for (const auto& entry : fs::directory_iterator(".")) {
		if (entry.is_regular_file()) {
			fileNames.push_back(entry.path().filename().string());
		}
	}

	for (size_t i=0; i<fileNames.size(); ++i) {
		if (fileNames[i] == exeName)
			return true;
	}

	//must end in .exe
	if (exeName.substr(exeName.size() - 4, 4) != ".exe")
		return false;

	return false;
}

//returns true if `path` is a valid path that starts from home.dir.
bool isValidPath(string& path) {
	return fs::exists(rootPath + path);
}

//this function adds `confinedFile` to the Executable object in executables whose name is exeName.
//if there is no exeName in the current working directory print error and do nothing
//if there is no Executable object in executables named exeName, but there is an exeName in the current working directory, then add a new Executable named exeName to executables
void addPermisionToExecutable(string& exeName, string& confinedFile) {

	if (!isExecutable(exeName)) {
		cout << "there is no executable in the current working directory named " << exeName << endl;
		return;
	}

	for (size_t i=0; i<executables.size(); ++i) {
		if (executables[i]->name == exeName) {

			//if there already is a confined file with the same path, then replace it
			for (size_t j=0; j<executables[i]->permissions.size(); ++j) {
				if (executables[i]->permissions[j].substr(0, executables[i]->permissions[j].size() - 4) == confinedFile.substr(0, confinedFile.size() - 4)) {
					executables[i]->permissions[j] = confinedFile;
					return;
				}
			}
			executables[i]->permissions.push_back(confinedFile);
			return;
		}
	}

	//if you reach here then there is no such exe, so add it
	Executable* newExe = new Executable;
	newExe->name = exeName;
	newExe->permissions.push_back(confinedFile);
	executables.push_back(newExe);
}



//this function executes cd with the given args
void executeCD(vector<string>& args) {
	if (args.size() != 2) {
		cout << "usage cd: `cd [directory]`" << endl;
		return; 
	}

	//if user tried `cd ..` and cwd is home.dir, then error out
	if (args[1] == ".." && cwd == "/home.dir") {
		cout << "home.dir has no parent" << endl;
		return;
	}

	string directory = args[1];

	if (hasSlash(directory)) {
		if (containsDotDot(directory)) {
			cout << "cannot use .. when specifying absolute path" << endl;
			return;
		}
		//add the rootPath
		directory = rootPath + directory;
	}

	//just execute cd with this arg
	 if (chdir(directory.c_str()) != 0)
        std::cerr << "Failed to change directory to " << directory << std::endl;

    updateCWD();
}

//this function executes pwd with the given args
void executePWD() {
	updateCWD();
	cout << cwd << endl;
}

//this function executes ls with the given args
void executeLS() {
	system("ls");
}

//this function executes rm with the given args (but here, rm only removes files)
void executeRM(vector<string>& args) {
	if (args.size() != 2) {
		cout << "usage rm: `rm [file]`" << endl;
		return;
	}
	string command = "rm " + args[1];
	system(command.c_str());
}

//this function executes rm -r with the given args (meaning it only removes directories)
void executeRMDIR(vector<string>& args) {
	if (args.size() != 2) {
		cout << "usage rmdir: `rm [file]`" << endl;
		return;
	}
	string command = "rm " + args[1] + " -r";
	system(command.c_str());
}

//this function executes cp with the given args (but it only works for copying files)
void executeCPFILE(vector<string>& args) {
	if (args.size() != 3) {
		cout << "usage cpfile: `cpfile [file] [destination]`" << endl;
		return;
	}

	string file = args[1];
	string dest = args[2];

	if (hasSlash(dest)) {
		if (containsDotDot(dest)) {
			cout << "cannot use .. when specifying absolute path" << endl;
			return;
		}
		//add the rootPath
		dest = rootPath + dest;
	}

	if (hasSlash(file)) {
		if (containsDotDot(file)) {
			cout << "cannot use .. when specifying absolute path" << endl;
			return;
		}
		//add the rootPath
		file = rootPath + file;
	}

	string command = "cp " + file + " " + dest;
	system(command.c_str());
}

//this function executes cp -r with the given args (meaning it only copies directories)
void executeCPDIR(vector<string>& args) {
	if (args.size() != 3) {
		cout << "usage cpdir: `cpdir [directory] [destination]`" << endl;
		return;
	}

	string file = args[1];
	string dest = args[2];

	if (hasSlash(dest)) {
		if (containsDotDot(dest)) {
			cout << "cannot use .. when specifying absolute path" << endl;
			return;
		}
		//add the rootPath
		dest = rootPath + dest;
	}

	if (hasSlash(file)) {
		if (containsDotDot(file)) {
			cout << "cannot use .. when specifying absolute path" << endl;
			return;
		}
		//add the rootPath
		file = rootPath + file;
	}

	string command = "cp " + file + " " + dest + " -r";
	system(command.c_str());
}

//this function executes mv with the given args
void executeMV(vector<string>& args) {
	if (args.size() != 3) {
		cout << "usage mv: `mv [file] [directory]`" << endl;
		return;
	}

	string file = args[1];
	string directory = args[2];

	if (hasSlash(directory)) {
		if (containsDotDot(directory)) {
			cout << "cannot use .. when specifying absolute path" << endl;
			return;
		}
		//add the rootPath
		directory = rootPath + directory;
	}

	if (hasSlash(file)) {
		if (containsDotDot(file)) {
			cout << "cannot use .. when specifying absolute path" << endl;
			return;
		}
		//add the rootPath
		file = rootPath + file;
	}

	string command = "mv " + file + " " + directory;
	system(command.c_str());
}

//this function executes mkdir with the given args, but you can't make a directory called "home.dir"
void executeMKDIR(vector<string>& args) {
	if (args.size() != 2) {
		cout << "usage mkdir: `mkdir [directory]`" << endl;
		return;
	}

	//cannot make a directory called home.dir
	if (args[1] == "home.dir") {
		cout << "cannot make a directory called home.dir" << endl;
		return;
	}

	string newDir = args[1];
	string command = "mkdir " + newDir;
	system(command.c_str());
}

//this function pretends to run the program by printing messages to the screen
void executeRUN(vector<string>& args) {
	if (args.size() < 2) {
		cout << "usage run: `run [executable name] file1(xx),file2(xx),file3(xx)...` or `run [executable]`" << endl;
		return;
	}

	string exeName = args[1];

	if (!isExecutable(exeName)) {
		cout << args[1] << " is not an executable in the current working directory" << endl;
		return;
	}

	

	//if only two args, then we just run without setting any permissions
	if (args.size() == 2) {
		cout << "sending " << exeName << " from guard to UM..." << endl;
		sleep(5);
		cout << "done" << endl;
		cout << "running " << exeName << "!" << endl;
		return;
	}

	//this contains the file names of the files to which we are restring the executable
	vector<string> permissions = splitStringByChar(args[2], ',');
	
	//all file names in permissions should be absolute paths (for now), and must end in the permissions (ie (01), (10), (11))
	for (size_t i=0; i<permissions.size(); ++i) {
		string confinedFile = permissions[i];

		//it must contain (xx)
		if (confinedFile.size() <= 4) {
			cout << confinedFile << " is too short; confined files must contain (01), (10), (11)" << endl;
			return;
		}

		string path = confinedFile.substr(0, confinedFile.size() - 4);
		string permission = confinedFile.substr(confinedFile.size() - 4, 4);

		if (!isValidPath(path)) {
			cout << confinedFile << " has an invalid path; paths must be absolute" << endl;
			return;
		}

		if (permission != "(01)" && permission != "(10)" && permission != "(11)") {
			cout << confinedFile << " has an invalid permission; permissions are either (01), (10), (11)" << endl;
			return;
		}
	}

	cout << "sending " << exeName << " from guard to UM..." << endl;
	sleep(5);
	cout << "done" << endl;
	cout << "running " << exeName << "!" << endl;
}


//this function disables the given peripheral
void executeDISABLE(vector<string>& args) {
	if (args.size() != 2) {
		cout << "usage disable: `disable [peripheral]`" << endl;
		return;
	}

	if (args[1] == "monitor") {
		cout << "disabling monitor" << endl;
		monitor = false;
		return;
	}

	if (args[1] != "monitor" && args[1] != "camera" && args[1] != "microphone" && args[1] != "speaker" && args[1] != "headphonejack" && args[1] != "keyboard" && args[1] != "trackpad" && args[1] != "network" && args[1] != "gps") {
		cout << args[1] << " is not a known peripheral" << endl;
		return;
	}

	cout << args[1] << " disabled" << endl;
}


//this function sets the permissions of the given executable to the given permission
//args must contain {"setperms", "program.exe", "path1(xx),path2(xx),path3(xx),..."} where (xx) is (00), (01), (10), or (11)
void executeSETPERMS(vector<string>& args) {
	if (args.size() != 3) {
		cout << "usage setperms: `setperms [executable] file1(xx),file2(xx),file3(xx)...`" << endl;
		return;
	}

	string exeName = args[1];

	if (!isExecutable(exeName)) {
		cout << exeName << " is not an executable in the current working directory" << endl;
		return; 
	}

	//this contains the file names of the files to which we are restricting the executable
	vector<string> permissions = splitStringByChar(args[2], ',');

	//all file names in permissions should be absolute paths, and must end in the permissions (ie (00), (01), (10), (11))
	for (size_t i=0; i<permissions.size(); ++i) {
		string confinedFile = permissions[i];

		//it must contain (xx)
		if (confinedFile.size() <= 4) {
			cout << confinedFile << " is too short; confined files must contain (00), (01), (10), or (11)" << endl;
			return;
		}

		string path = confinedFile.substr(0, confinedFile.size() - 4);
		string permission = confinedFile.substr(confinedFile.size() - 4, 4);

		if (!isValidPath(path)) {
			cout << confinedFile << " has an invalid path; paths must be absolute" << endl;
			return;
		}

		if (permission != "(00)" && permission != "(01)" && permission != "(10)" && permission != "(11)") {
			cout << confinedFile << " has an invalid permission; permissions are either (01), (10), (11)" << endl;
			return;
		}

		addPermisionToExecutable(exeName, confinedFile);
	}
}

//this functions shows the permissions of the given executable
void executeSHOWPERMS(vector<string>& args) {
	if (args.size() != 2) {
		cout << "usage showperms: `showperms [executable]`" << endl;
		return;
	}

	string exeName = args[1];

	if (!isExecutable(exeName)) {
		cout << exeName << " is not an executable in the current working directory" << endl;
		return; 
	}

	//find it in `executables`
	for (size_t i=0; i<executables.size(); ++i) {

		
		if (executables[i]->name == exeName) {
			//print out the confined files
			for (size_t j=0; j<executables[i]->permissions.size(); ++j) {
				cout << executables[i]->permissions[j] << endl;
			}

			map<string, bool>::iterator permsIt = executables[i]->hardware_permissions.begin();
			while (permsIt != executables[i]->hardware_permissions.end()) {
				cout << permsIt->first << ": " << permsIt->second << endl;
				permsIt++;
			}

			return;
		}
	}

	//TODO NIKO:
	//print the peripheral permissions of the given executable


	cout << exeName << " has no restrictions" << endl;
}

//this function clears all the permissions of the given executable
void executeCLEARPERMS(vector<string>& args) {
	if (args.size() != 2) {
		cout << "usage clearperms: `clearperms [executable]`" << endl;
		return;
	}

	string exeName = args[1];

	for (int i=0; i<executables.size(); ++i) {
		if (executables[i]->name == exeName) {
			executables[i]->permissions.clear();
			return;
		}
	}

	cout << exeName << " is not an executable" << endl;
}




void executeENABLE(vector<string>& args) {
	if (args[1] == "monitor") {
		cout << "monitor enabled" << endl;
		monitor = true;
		return;
	}
	if (args[1] == "camera") {
		cout << "camera enabled" << endl;
		camera = true;
		return;
	}
	if (args[1] == "microphone") {
		cout << "microphone enabled" << endl;
		microphone = true;
		return;
	}
	if (args[1] == "speaker") {
		cout << "speaker enabled" << endl;
		speaker = true;
		return;
	}
	if (args[1] == "headphonejack") {
		cout << "headphonejack enabled" << endl;
		headphonejack = true;
		return;
	}
	if (args[1] == "keyboard") {
		cout << "keyboard enabled" << endl;
		keyboard = true;
		return;
	}
	if (args[1] == "trackpad") {
		cout << "trackpad enabled" << endl;
		trackpad = true;
		return;
	}
	if (args[1] == "network") {
		cout << "network enabled" << endl;
		network = true;
		return;
	}
	if (args[1] == "gps") {
		cout << "gps enabled" << endl;
		gps = true;
		return;
	}

	cout << "unknown peripheral: " << args[1] << endl;
}



void executeINSERTING(vector<string>& args) {
	//Checks the size of the argument given if it is not 2 it tells the user the expected size and returns
	if (args.size() != 2){
		cout << "Invalid usage size of 2 expected instead recieved" + args.size() << endl;
		return;
	}

	string exeName = args[1];

	for (int i=0; i < executables.size(); i++) {
		if (exeName == executables[i]->name) {
			cout << "Valid executable inserted" << endl;
			cout << "The current permisions of the inserted file are as follows:" << endl;
			for (string& perms : executables[i] -> permissions){
				cout << perms << endl;
			}

			//TODO NIKO:
			//print the peripheral permissions of the given executable

			map<string, bool>::iterator permsIt = (executables[i]->hardware_permissions).begin();
			while (permsIt != (executables[i]->hardware_permissions).end()) {
				cout << permsIt->first << ": " << permsIt->second << endl;
				permsIt++;
			}

			return;
		}
	}

	cout << "Invalid executable" << endl;

}

	

void executeSETPPERMS(vector<string>& args) {
	if (args.size() != 4) {
		cout << "usage error" << endl;
		return;
	}
	if(args[3] != "enable" && args[3] != "disable"){
		cerr << "usage error. args[0] must contain either \"enable\" or \"disable\"." << endl;
		return;
	}

	//we expect args[0] to be enable or disable, args[1] to be the executable name, and args[2] to be the permissions
	string command = args[3];
	string exeName = args[1];
	string permissionsString = args[2];

	//permissionsString should be "mouse,network,microphone,..."

	vector<string> permissions = splitStringByChar(permissionsString, ',');
	for(int i = 0; i < permissions.size(); ++i){
		if(permissions[i] != "monitor" && permissions[i] != "camera" && permissions[i] != "microphone" && permissions[i] != "speaker" && permissions[i] != "headphonejack" && permissions[i] != "keyboard" && permissions[i] != "trackpad" && permissions[i] != "network" && permissions[i] != "gps"){
			cerr << "Incorrect usage: args[2] must contain any of: monitor, camera, microphone, speaker, headphonejack, keyboard, trackpad, network, gps\nFor example, if you would like to enable the camera, the microphone, and the speaker, then args[2] should contain \"camera,microphone,speaker\" in any order. It MUST be all lowercase." << endl;
			return;
		}
	}



	if(command == "enable"){
		for (int i=0; i<executables.size(); ++i) {

			if (executables[i]->name == exeName) {
				for(int i = 0; i < permissions.size(); ++i){
					cout << permissions[i] << endl;
					executables[i]->hardware_permissions[permissions[i]] = true;
				}
			}
		}
	}
	else{
		for (int i=0; i<executables.size(); ++i) {
			if (executables[i]->name == exeName) {
				for(int i = 0; i < permissions.size(); ++i){
					executables[i]->hardware_permissions[permissions[i]] = false;
				}
			}
		}

	}
}


//this function decides what command is attempted to be run and calls the corresponding function
void parseCommand(const string& command) {
	vector<string> args;
	split(command, args);

	if (args.size() == 0)
		return;

	if (args[0] == "help") {
		cout << "cd\npwd\nls\nrm\nrmdir\ncp\nmv\nmkdir\nrun\ndisable\nsetperms\nshowperms\n";
		return;
	}

	if (args[0] == "cd") {
		executeCD(args);
		return;
	}

	if (args[0] == "pwd") {
		executePWD();
		return;
	}

	if (args[0] == "ls") {
		executeLS();
		return;	
	}

	if (args[0] == "rm") {
		executeRM(args);
		return;		
	}

	if (args[0] == "rmdir") {
		executeRMDIR(args);
		return;		
	}
	
	if (args[0] == "cpfile") {
		executeCPFILE(args);
		return;
	}

	if (args[0] == "cpdir") {
		executeCPDIR(args);
		return;
	}

	if (args[0] == "mv") {
		executeMV(args);
		return;		
	}
	
	if (args[0] == "mkdir") {
		//cannot make a directory called `home`
		executeMKDIR(args);
		return;		
	}

	if (args[0] == "run") {
		executeRUN(args);
		return;
	}
	
	if (args[0] == "disable") {
		executeDISABLE(args);
		return;
	}

	if (args[0] == "clearperms") {
		executeCLEARPERMS(args);
		return;
	}

	if (args[0] == "setperms") {
		executeSETPERMS(args);
		return;
	}

	if (args[0] == "showperms") {
		executeSHOWPERMS(args);
		return;
	}

	if (args[0] == "enable") {
		executeENABLE(args);
	}

	if (args[0] == "setpperms") {
		executeSETPPERMS(args);
		return;
	}

	if (args[0] == "inserting") {
		executeINSERTING(args);
		return;
	}

	cout << "command not recognized" << endl;
}



int main() {
	string command;

	Executable* textEditor = new Executable("tetris.exe");
	Executable* tetris = new Executable("tetris.exe");

	executables.push_back(textEditor);
	executables.push_back(tetris);


	cout << "Welcome to the shell module." << endl;
	cout << "type `help` for a list of supported commands" << endl;

	rootPath = std::filesystem::current_path().string();

	cwd = std::filesystem::current_path().string();

	if (chdir("home.dir") != 0)
        std::cerr << "Failed to change directory to home.dir" << std::endl;

    updateCWD();

	while (true) {
		cout << ">";

		//read the command into `command`
		getline(cin, command);
		parseCommand(command);
	}
}