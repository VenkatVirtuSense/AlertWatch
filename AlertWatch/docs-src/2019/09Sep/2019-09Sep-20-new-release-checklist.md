# Checklist for making a new VirtuAlert release
This is descriptive based on how I used to do it and how I believe Mengyuan now does it.
At some point I showed Mengyuan how this is done, and she does all the releases now, 
but I don't know what happened to the documentation for that, if there was any.
It may have just been Slack messages, or she may have written it down elsewhere.

1. The developer(s) agree on which Git commit of VirtuAlert and AlertWatch will be used to build the release.
2. The developer(s) use the make-release-2 script to build the release.
3. The make-release script should be deterministic, so they can compare hashes of the release to make sure that everyone built the same thing.
4. The release package is manually installed on a testing sensor.
5. Automatic testing, or manual testing with pre-recorded data may be performed.
6. Manual testing is performed. If the release fails, fix the code and return to Step 1.
7. After all tests have passed, at least one developer must sign the release with their private key. The auto-updater will not trust a release if it is not signed by Mengyuan or Troy. In the future we want to add Shashank as a signer, and require two different valid signatures to increase security. The public keys are saved and described [here](AlertWatch/keyring-readme.md).
8. One developer uploads the release package and signature files to the update server via SFTP.
9. One developer sets the update commands that will tell the production Orbbecs to install that version.
10. After some time has passed, the update commands are removed. Orbbecs that successfully updated will stay on their new version. Orbbecs that failed to update will stop trying to update and stay on the old version.
11. The [config server frontend page](https://vstalert-update.com/config-frontend) can be used to check which sensors updated. The config server will show the most popular version in small grey text. So when an update starts, the new version will be black and heavier. Once the new version is more popular than the old version, the new version will be shown in grey and the sensors that are stuck on the old version, or that are using a testing version, will be shown in heavy black text.
12. The config server frontend will also show which sensors are monitoring, and it will show "(BAD)" if their heartbeat has stopped.