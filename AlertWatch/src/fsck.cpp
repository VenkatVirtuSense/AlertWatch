#include "fsck.h"
#include <filesystem>
#include <fstream> 
#include <sstream>
#include <iostream>

#include <QProcess>
#include <QDebug>

#define TIMEOUTMS 5000
#define GRUB_UPDATE_TIMEOUTMS 30000

using namespace std;

static const Logger* logger;

bool toggle_fsck_at_reboot(const bool enable, const Logger& aw_logger) {
    logger = &aw_logger;

    const string grub_path = "/etc/default/grub";
    const auto grub_content = read_file(grub_path);
    const auto modified_grub_content = toggle_fsck_at_reboot_grub(grub_content, enable);
    const bool write_grub_rc = write_system_file(grub_path, modified_grub_content);
    const bool update_grub_rc = update_grub_config() == 0 ? true : false;

    const string mount_path = "/etc/fstab";
    const auto mount_content = read_file(mount_path);
    const auto modified_mount_content = toggle_fsck_at_reboot_mount(mount_content, enable);
    const bool write_mount_rc = write_system_file(mount_path, modified_mount_content);

    if (!(write_grub_rc && update_grub_rc && write_mount_rc)) {
        ostringstream log_s;
		log_s << "KON3PSDC write_grub: " << write_grub_rc << ", update_grub: " << update_grub_rc << ", write_mount: " << write_mount_rc;
        logger->write_line(log_s.str());
    }
    return write_grub_rc && update_grub_rc && write_mount_rc;
}

string toggle_fsck_at_reboot_grub(const string& content, const bool enable) {
    const string target_setting = enable ? "GRUB_CMDLINE_LINUX_DEFAULT=\"fsck.mode=force fsck.repair=yes\"" : "GRUB_CMDLINE_LINUX_DEFAULT=\"\"";
    stringstream input(content);
    stringstream output;
    string line;
    while (getline(input, line)) {
        if (line.find("GRUB_CMDLINE_LINUX_DEFAULT") == string::npos) {
            output << line << endl;
            continue;
        } 
        output << target_setting << endl;
    }
    return output.str();
}

string toggle_fsck_at_reboot_mount(const string& content, const bool enable) {
    stringstream input(content);
    stringstream output;
    string line;
    while (getline(input, line)) {
        if (line.find("#") == 0) {
            output << line << endl;
            continue;
        }
        auto attributes = QString::fromStdString(line).split(" ");
        if (enable) {
            if (attributes[1] == "/") {
                attributes.replace(attributes.size() - 1, "1"); // mount point is / root
            } else {
                attributes.replace(attributes.size() - 1, "2");
            }
        } else {
            attributes.replace(attributes.size() - 1, "0");
        }
        output << attributes.join(" ").toStdString() << endl;
    }
    return output.str();
}

bool write_system_file(const string& src_path, const string& modified_content) {
    filesystem::path src_fs(src_path);
    const string src_file_name = src_fs.filename();
    const string partial_path = "/tmp/" + src_file_name;
    ostringstream log_s;
    // 1. make a partial file
    if (const int rc = sudo_cp_file(src_path, partial_path); rc != 0) {
        log_s << "KON3PSDC sudo_cp_file failed: " << rc;
        logger->write_line (log_s.str());
        return false;
    }
    if (const int rc = change_write_permission(partial_path, "g+w,o+w"); rc != 0) {
        log_s << "KON3PSDC change_write_permission o+w failed: " << rc;
        logger->write_line (log_s.str());
        return false;
    }
    // 2. apply changes to the partial file
    if (! write_file(modified_content, partial_path)) {
        log_s << "KON3PSDC write_file failed";
        logger->write_line (log_s.str());
        return false;
    }
    if (const int rc = change_write_permission(partial_path, "g-w,o-w"); rc != 0) {
        log_s << "KON3PSDC change_write_permission o-w failed: " << rc;
        logger->write_line (log_s.str());
        return false;
    }
    // 3. `sudo mv partial src`
    if (const int rc = sudo_mv_file(partial_path, src_path); rc != 0) {
        log_s << "KON3PSDC sudo_mv_file failed: " << rc;
        logger->write_line (log_s.str());
        return false;
    }
    return true;
}

string read_file(const string &path) {
    ifstream file(path);
    if (!file) {
        return "";
    }
    stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

bool write_file(const string &content, const string &path) {
    ofstream file(path);
    if (!file) {
        cerr << strerror(errno) << endl;
        return false;
    }
    file << content;
    return true;
}

int sudo_cp_file(const string &src, const string &dest) {
    return run_command_with_sudo(QStringList{"cp", QString::fromStdString(src), QString::fromStdString(dest)}, TIMEOUTMS);
}

int sudo_mv_file(const string &src, const string &dest) {
    return run_command_with_sudo(QStringList{"mv", QString::fromStdString(src), QString::fromStdString(dest)}, TIMEOUTMS);
}

int change_write_permission(const string &path, const string &arg) {
    return run_command_with_sudo(QStringList{"chmod", QString::fromStdString(arg), QString::fromStdString(path)}, TIMEOUTMS);
}

int update_grub_config() {
    return run_command_with_sudo(QStringList{"update-grub"}, GRUB_UPDATE_TIMEOUTMS);
}

int run_command_with_sudo(const QStringList& command, const int timeout) {
    QProcess p;
    p.start("sudo", command);
    if (! p.waitForFinished(timeout)) {
        p.kill();
        return 1;
    }
    return p.exitCode();
}