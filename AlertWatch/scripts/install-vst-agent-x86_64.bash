#!/usr/bin/env bash
# Usage: sudo bash install-vst-agent-x86_64.bash
# Attempts to install the system agent, if needed.

set -euo pipefail

# Exit if the agent appears to already be running
systemctl is-enabled vst_agent_blue > /dev/null && exit 1

mkdir -p /home/vst/VirtuSense/Agent/persistent
mkdir -p /home/vst/VirtuSense/Agent/versions

curl \
--cacert installed-version/Alert/cacert.pem \
--proto '=https' --tlsv1.2 --fail \
--user "user:ivy spill flask dent scoff dill dove panda taunt wilt" \
--output /etc/systemd/system/vst_agent_blue.service \
--limit-rate 200000 \
--max-time 3600 \
https://vstalert-update.com/alert-updates/agent/bootstrap/vst_agent_blue_x86_64.service

echo "7c3476c29c9d1512c21cbc106a7bd3d5301ea050d454b1c75112766252f92f7f956a36d0b66f3143ae3eea7b937235db  /etc/systemd/system/vst_agent_blue.service" | sha384sum --check

curl \
--cacert installed-version/Alert/cacert.pem \
--proto '=https' --tlsv1.2 --fail \
--user "user:ivy spill flask dent scoff dill dove panda taunt wilt" \
--output /home/vst/VirtuSense/Agent/versions/Agent_blue \
--limit-rate 200000 \
--max-time 3600 \
https://vstalert-update.com/alert-updates/agent/bootstrap/Agent-7cf72b22-x86_64

echo "7cf72b2290f76af60297257f99febf8f322e8fee46fcff3e2ef742e82afe311284b5227d972dbeca2966d56e6315f749  /home/vst/VirtuSense/Agent/versions/Agent_blue" | sha384sum --check

chmod 700 /home/vst/VirtuSense/Agent/versions/Agent_blue

sync --file-system /home/vst/VirtuSense/Agent/versions/Agent_blue

systemctl daemon-reload
systemctl start vst_agent_blue
systemctl enable vst_agent_blue
