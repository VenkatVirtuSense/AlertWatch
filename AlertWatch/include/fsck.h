#pragma once

#include "logger.h"
#include <string>
#include <QStringList>

bool toggle_fsck_at_reboot(const bool enable, const Logger& aw_logger);
bool enable_fsck_at_reboot();
bool disable_fsck_at_reboot();
std::string toggle_fsck_at_reboot_grub(const std::string& content, const bool enable);
std::string toggle_fsck_at_reboot_mount(const std::string& content, const bool enable);

int change_write_permission(const std::string &path, const std::string &arg);
bool decide(const bool input_flag);
std::string read_file(const std::string &path);
bool write_file(const std::string &content, const std::string &path);
bool write_system_file(const std::string& src_path, const std::string& modified_content);
int sudo_cp_file(const std::string &src, const std::string &dest);
int sudo_mv_file(const std::string &src, const std::string &dest);
int update_grub_config();
int run_command_with_sudo(const QStringList& command, const int timeout);