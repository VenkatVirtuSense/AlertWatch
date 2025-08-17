#!/usr/bin/env bash

# (1.) Read input arguments
if [ $# -ne 4 ]; then
	echo "Usage: $0 [pwd to the target usb drive] $1 [start target nuc serial number] $2 [end target nuc serial number] $3 [expected update version]"
	exit 1
fi
TARGET_USB_DIR="$1"
NUC_SERIAL_NUM_START="$2"
NUC_SERIAL_NUM_END="$3"
EXPECTED_VERSION="$4"
echo "Start making usb-updater-drive ..."

# (2.) Set write permission
# TODO

# (3.) Create root config file if not exist
if [ ! -f "$TARGET_USB_DIR/usb_updater_config.json" ]; then
	touch "$TARGET_USB_DIR/usb_updater_config.json"
	echo "created file: $TARGET_USB_DIR/usb_updater_config.json"
	# Generate id for new usb-updater
	NEW_UPDATER_ID=$(dd if=/dev/urandom bs=5 count=1 | base32)
	json="{ \"id\": \"$NEW_UPDATER_ID\", \"enable_sync_vstsd\": \"false\" }"
	echo "$json" > "$TARGET_USB_DIR/usb_updater_config.json"
fi
echo "Complete setting root config file ..."

# (4.) Create directories if not exist
declare -a dir_list=("alert-config-reports" "alert-update-configs" "alert-updates" "cloud-configs" "usb-updater-logs" "vst_sd" "last_effective_settings")
for dir in "${dir_list[@]}"; do
	if [ ! -d "$TARGET_USB_DIR/$dir" ]; then
		mkdir -p "$TARGET_USB_DIR/$dir"
		echo "created dir: $TARGET_USB_DIR/$dir"
	fi
done
echo "Complete setting directories ..."

# (5.) Set/Update usb-updater
# a. Get cloud_config.json file (for aw-config and va-dynamic settings update)
# CLOUD_CONFIG_STR=$(echo $(jq -r . < ~/VirtuSense/VirtuAlert/alert_watch_persistent/cloud_config.json) | sed 's/"/\\"/g') # have to convert each '"' to '\"'
# TODO: get the whole config json from ACS (e.g. config_curl.reply_buffer in Watchdog::got_config_reply)
# config_json="{ \"acs_reply\": { \"config_sep\":\"$CLOUD_CONFIG_STR\", \"sshd\": { \"enable_until\": null, \"authorized_keys\": \
# [\"ssh-rsa AAAAB3NzaC1yc2EAAAADAQABAAABgQD33HzRitJzMdB2JDhlEM6O7LncnLcq+Bk65XcYAZes0SeD2wXw/GdL3L5VJoayCxLlRUWgSU34S9U4Rs8Z44hUKej2LXJnuhfBaNh \
# KB7ZTRTsOJrbes3BK20MBkIy5HBVQEYjxWD9OUylDTFgX0zQdW55v4ptJOpIfYrXbXuepEh+gcvhpR/5zyhCmvWz76HFMm5C8BKnoLx321crvU2vlmruDveF33H3X+SY2TnYD0pFZd4uUl \
# G8LaHRinnNgh3tvTcQ4ex/+T7yrIf5L9FTn4aHclMazov199ZtTo6TL+3pnOFFS4RXUZs6caccM7dffmSzyoUaq48bv9b7E2y1zlBFNxwu+2moeagWyuYspMJMdkUutydx1gqV2TkVwnZ+ \
# y3+wNKsfViGkRfUDkTi9r1jtiwQ6bDhveU2q7sgy5uI6b/qkfCts300w3PMA/hPwRlOp0jHSom4AcarjvP41Oz0L2pqfcNX/huuIlyAlKAOfO1pHm97Y2ed1oRrCWz5M= vst@vstalert\", \
# \"ssh-rsa AAAAB3NzaC1yc2EAAAADAQABAAACAQChbbl/QxeS617XNvoBZruDCgUX/qfSHAZGPjXvY5ZGs/aUDcY2oDiAmG+gRwE7ygPZOGaCG5QdCJSoc/oklyNFkTVhOvNBy4A6rG0U \
# nVD75K8hVUzC3xBvRXgfUC9GbfaxvrNEN6G/mWAksHEgeCj/xOnWwWvOEBTENkxHW3Y4Q8wAc5dpovr9X4/K690A8W+6omLngYtc1rCtLaWTwXu8qKllFBTdwJsODhmZ3MSiNGM8NTNJPJ \
# IYhMtNsEhcXlJ5pR/lG2zSEByLz7jNDkMofVr3zyilk+jk4+DWMP+s4eD8+mVekZiWcwNbwcS4e9sD4UY4v63w1utMxtb8uVJcTysa6ARvK74v0Aaua0YWSoyyqGSNBFphnAP4T4qzVRtb \
# GY1LhwL5VHKiVs1kkfUhkuhDr1E1X1MrA6ASNYai1KPvG7WRtEDcwr2cFI5dBB/4yet9lqvhkiYsyrpeqp84yr57+MLr4WWZLRrkDlviZ201wnoh6njSQ0X3PMYxoPc3RGO46SIgu+/3qV \
# MRkhl7aSOz58sXtdeKFjdGBC0HmTXQctjOnbrx/Ig5usIie8a3D2hTHOHp032bIyxGkzKxIAP8717CHiIixr/2Z4fGwaKd3QLS+Pd+agQeJlc7vZa/m17aX/qtiU4s56apn8fKc6soSSLE \
# td9dqlVgaxLzsw== kasturij@virtusense.com\", \
# \"ssh-rsa AAAAB3NzaC1yc2EAAAADAQABAAABgQCojf+FEU19mPBUbEwfYEBdmrKgLm5WAvQnliIOr6qI8FvLfirhsk1xYSgtC0f4rjPXJ90sO/tCfPKIP6OqQE7+Di6O386yZ5fHKUFo \
# Tf5DGngRfARzQssQIGVY30n32fpwfpCEtSI81fFODIm5Yl9ZQJt4wLMMSkSVjSCO13rWG0Y8xGju5oIDL5qC1BAE9Py+ea18xXb5NRM24VDoFHD0XMKvhxnzcUQM9ohtNRn16DbQH8C3OL \
# yAJPj7Mq11paarvUJ1n1fNvXMt+VlISq80xSoLD+o9AyEEP6nNlKFQ8NQzOL/xkkqaT342oPlTTN081GXQq5IsjWxDOXOrXfevqewm3q3jyuDssct03E8RaxceUC2zNRjnAWJt7xk2LhBP \
# BVwpf5t3qoCWWrWcXOPlfLdQBsCr4pssHN0mVgzoSrzFQqvIqA6NwuOfDjQSd5EeplUfymLW40SeHxY7m5Hl5ygNSzlj9d7UM9zjuBEB6kLAomirFJZI6mDr72Dsy7M= ubuntu@ubuntu \
# -X510UNR\" ] }, \"download_list\":null, \"update_command\":null } }"

# Will set to empty here. Use make-config-json.bash explicitly to generate config json
config_json=""
# b. Get expected version from input if any
version_json="{ \"expected_version\": \"$EXPECTED_VERSION\" }"
# c. Set cloud_config and expected version
for i in $(seq $NUC_SERIAL_NUM_START $NUC_SERIAL_NUM_END); do
	NUC_ID=$i
	for ((j = 0; j < $((8-${#i})); j++)); do
		NUC_ID="0${NUC_ID}"
	done
	echo "$config_json" > "$TARGET_USB_DIR/cloud-configs/$NUC_ID.json"
	echo "$version_json" > "$TARGET_USB_DIR/alert-update-configs/$NUC_ID.json"
done
# d. Copy version tarballs and signature files (for alert version update)
if [ ! -z $EXPECTED_VERSION ]; then
	cp ~/VirtuSense/VirtuAlert/version-tarballs/VirtuAlert-$EXPECTED_VERSION.tar.gz $TARGET_USB_DIR/alert-updates
	cp ~/VirtuSense/VirtuAlert/version-tarballs/VirtuAlert-$EXPECTED_VERSION.tar.gz.sig $TARGET_USB_DIR/alert-updates
fi
echo "Complete copying files and commands ..."

# (6.) Complete
echo "Make a usb-updater-drive done ..."
