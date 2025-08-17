#!/usr/bin/env bash

SRC=/media/ubuntu/VST_SD_config
DEST=~/VirtuSense/VirtuAlert

pushd $DEST > /dev/null

cp $SRC/api-key.txt .
cp $SRC/VsAlertSettings-local.xml .
cp $SRC/watchdog-config-local.json .

popd > /dev/null
