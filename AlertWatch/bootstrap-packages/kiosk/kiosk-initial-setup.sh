#!/bin/bash

export DEBIAN_FRONTEND=noninteractive

# setup passwordless sudo for user
username=$(whoami)
# Check if the sudoers entry already exists
if ! sudo grep -qE "^\s*$username\s+ALL=\(ALL\)\s+NOPASSWD: ALL(\s+#.*)?$" /etc/sudoers; then
  # Add the sudoers entry to allow the user to run sudo without a password
  echo "$username ALL=(ALL) NOPASSWD: ALL" | sudo tee -a /etc/sudoers
fi
# add main, universe and multiverse repositories
sudo add-apt-repository main
sudo add-apt-repository universe
sudo add-apt-repository multiverse

# Update system and install required packages
sudo apt-get update


sudo apt-get install -y xfce4 --no-install-recommends
sudo apt-get install -y xfce4-goodies --no-install-recommends


# Set Xfce as the default interface
sudo sed -i 's/^XSession=.*/XSession=xfce/' /var/lib/AccountsService/users/$(whoami)


# install libraries needed for enabling teamviewer popup
sudo apt install libpolkit-qt5-1-1 -y
sudo apt install policykit-1-gnome -y

# try to disable all snap auto-updates
sudo snap set system refresh.metered=hold
sudo snap refresh --hold

sudo sed -i 's/Prompt=lts/Prompt=never/' /etc/update-manager/release-upgrades

sudo sed -i 's/APT::Periodic::Update-Package-Lists "1";/APT::Periodic::Update-Package-Lists "0";/' /etc/apt/apt.conf.d/20auto-upgrades
sudo sed -i 's/APT::Periodic::Unattended-Upgrade "1";/APT::Periodic::Unattended-Upgrade "0";/' /etc/apt/apt.conf.d/20auto-upgrades
sudo systemctl restart unattended-upgrades

sudo systemctl stop    unattended-upgrades
sudo systemctl disable unattended-upgrades


# Configure gdm for auto-login for the user
GDM_CONFIG_FILE="/etc/gdm/custom.conf"
# Enable autologin for the user
sudo sed -i "/^AutomaticLoginEnable=/ s/.*/AutomaticLoginEnable=true/" "$GDM_CONFIG_FILE"
sudo sed -i "/^AutomaticLogin=/ s/.*/AutomaticLogin=$username/" "$GDM_CONFIG_FILE"

# Configure XFCE for kiosk mode
XFCE_CONFIG_DIR="$HOME/.config/xfce4"
mkdir -p "$XFCE_CONFIG_DIR/xfconf/xfce-perchannel-xml"

rm -f "$AUTOSTART_DIR/update-notifier.desktop"
rm -f "$AUTOSTART_DIR/update-notifier.desktop"


create_config() {
  local filename="$1"
  local content="$2"
  local target_file="$XFCE_CONFIG_DIR/xfconf/xfce-perchannel-xml/$filename"

  if [ ! -f "$target_file" ] || ! cmp -s <(echo "$content") "$target_file"; then
    echo "$content" > "$target_file"
  else
    echo "$filename is already configured."
  fi
}

create_config "xfce4-session.xml" '<?xml version="1.0" encoding="UTF-8"?>
<channel name="xfce4-session" version="1.0">
  <property name="general" type="empty">
    <property name="Failsafe" type="string" value="xfwm4"/>
    <property name="KioskMode" type="string" value="kiosk"/>
  </property>
</channel>'

create_config "xfce4-keyboard-shortcuts.xml" '<?xml version="1.0" encoding="UTF-8"?>
<channel name="xfce4-keyboard-shortcuts" version="1.0">
  <property name="commands" type="empty">
    <property name="default" type="empty">
      <property name="&lt;Primary&gt;&lt;Alt&gt;Delete" type="string" value=""/>
      <property name="&lt;Primary&gt;&lt;Alt&gt;l" type="string" value=""/>
    </property>
  </property>
</channel>'

create_config "xfce4-power-manager.xml" '<?xml version="1.0" encoding="UTF-8"?>
<channel name="xfce4-power-manager" version="1.0">
  <property name="xfce4-power-manager" type="empty">
    <property name="power-button-action" type="uint" value="0"/>
    <property name="lock-screen-suspend-hibernate" type="bool" value="false"/>
    <property name="logind-handle-lid-switch" type="bool" value="false"/>
    <property name="blank-on-ac" type="int" value="0"/>
    <property name="blank-on-battery" type="int" value="0"/>
    <property name="dpms-enabled" type="bool" value="false"/>
    <property name="dpms-on-ac-sleep" type="uint" value="0"/>
    <property name="dpms-on-ac-off" type="uint" value="0"/>
    <property name="dpms-on-battery-sleep" type="uint" value="0"/>
    <property name="dpms-on-battery-off" type="uint" value="0"/>
    <property name="brightness-switch-restore-on-exit" type="int" value="1"/>
    <property name="brightness-switch" type="int" value="0"/>
    <property name="show-tray-icon" type="bool" value="false"/>
    <property name="battery-button-action" type="uint" value="0"/>
    <property name="hibernate-button-action" type="uint" value="0"/>
    <property name="sleep-button-action" type="uint" value="0"/>
    <property name="inactivity-on-ac" type="uint" value="14"/>
    <property name="brightness-on-ac" type="uint" value="9"/>
  </property>
</channel>'

# delete all the existing background images
sudo rm -f /usr/share/backgrounds/xfce/*
sudo cp kiosk_background.png "/usr/share/backgrounds/xfce"

create_config "xfce4-desktop.xml" '<?xml version="1.0" encoding="UTF-8"?>
<channel name="xfce4-desktop" version="1.0">
  <property name="backdrop" type="empty">
    <property name="screen0" type="empty">
      <property name="monitoreDP" type="empty">
        <property name="workspace0" type="empty">
          <property name="color-style" type="int" value="0"/>
          <property name="image-style" type="int" value="5"/>
          <property name="last-image" type="string" value="/usr/share/backgrounds/xfce/kiosk_background.png"/>
        </property>
      </property>
    </property>
  </property>
  <property name="desktop-icons" type="empty"/>
  <property name="screen0" type="empty"/>
</channel>'

create_config "xfce4-notifyd.xml" '<?xml version="1.0" encoding="UTF-8"?>
<channel name="xfce4-notifyd" version="1.0">
  <property name="do-not-disturb" type="bool" value="true"/>
  <property name="initial-opacity" type="double" value="0.000000"/>
</channel>'


# Add xset commands to XFCE autostart
AUTOSTART_DIR="$XFCE_CONFIG_DIR/autostart"
mkdir -p "$AUTOSTART_DIR"

cat <<EOF > "$AUTOSTART_DIR/disable-dpms.sh"
#!/bin/bash
# Wait for the X server to be available
while ! xsetroot -display :0.0 -cursor_name left_ptr; do
  sleep 1
done

# Run xset commands
xset -dpms
xset s off
xset s noblank
EOF

chmod +x "$AUTOSTART_DIR/disable-dpms.sh"

cat <<EOF > "$AUTOSTART_DIR/disable-dpms.desktop"
[Desktop Entry]
Type=Application
Exec=$AUTOSTART_DIR/disable-dpms.sh
Hidden=false
NoDisplay=false
X-GNOME-Autostart-enabled=true
Name=Disable DPMS and Screen Blanking
Comment=Disables DPMS and screen blanking for kiosk mode
EOF

targets=("apt-daily.service" "apt-daily-upgrade.service")
for target in "${targets[@]}"; do
  if ! systemctl is-enabled "$target" | grep -q "masked"; then
    sudo systemctl mask "$target"
  else
    echo "$target is already masked."
  fi
done

# Reboot system to apply changes, but only if the user confirms
read -p "Reboot the system to apply changes? (y/n) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
  echo "Rebooting the system. Please wait..."
  sudo reboot
else
  echo "System reboot was not performed. Please reboot manually to apply the changes."
fi
