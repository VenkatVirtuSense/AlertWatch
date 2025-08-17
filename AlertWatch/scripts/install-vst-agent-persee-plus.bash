#!/usr/bin/env bash
# Usage: sudo bash install-vst-agent-arm.bash
# Attempts to install the system agent, if needed.

set -euo pipefail

# Exit if the agent appears to already be running
systemctl is-enabled vst_agent_blue > /dev/null && exit 1

mkdir -p ~/VirtuSense/Agent/persistent
mkdir -p ~/VirtuSense/Agent/versions

curl \
--cacert installed-version/Alert/cacert.pem \
--proto '=https' --tlsv1.2 --fail \
--user "user:ivy spill flask dent scoff dill dove panda taunt wilt" \
--output /etc/systemd/system/vst_agent_blue.service \
--limit-rate 100000 \
--max-time 3600 \
https://vstalert-update.com/alert-updates/agent/bootstrap/vst_agent_blue_persee_plus.service

# Different from what Git has, because ACS trims the newline

(echo "5d25b3aff8d15bac563a1dd7da9111d53f193c19a8497384854c0955e41f75604ab5ea2c763920ee94d4f2d858508db0  /etc/systemd/system/vst_agent_blue.service" | sha384sum --check) ||
(echo "949e07d9bd8df0502ce84d9f69a14c27ec1671d6687378f1e9dbfe1da19239fb312321bbc14cf82ed79e6d0583498a9f  /etc/systemd/system/vst_agent_blue.service" | sha384sum --check)

curl \
--cacert installed-version/Alert/cacert.pem \
--proto '=https' --tlsv1.2 --fail \
--user "user:ivy spill flask dent scoff dill dove panda taunt wilt" \
--output ~/VirtuSense/Agent/versions/Agent_blue \
--limit-rate 100000 \
--max-time 3600 \
https://vstalert-update.com/alert-updates/agent/bootstrap/Agent-2c499328-aarch64

echo "2c4993283ff3d053506449742a3eb4330fc274196ae9ae79a7134d65ab1022d1bda240737e3867cf9690d3ffd5610449  $HOME/VirtuSense/Agent/versions/Agent_blue" | sha384sum --check

chmod 700 ~/VirtuSense/Agent/versions/Agent_blue

sync --file-system ~/VirtuSense/Agent/versions/Agent_blue

systemctl daemon-reload
systemctl start vst_agent_blue
systemctl enable vst_agent_blue
