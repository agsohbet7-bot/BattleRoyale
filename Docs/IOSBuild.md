# iOS build prerequisites
Install Unreal Engine 5.6 and compatible Xcode on a Mac. Configure the Apple development team, unique bundle identifier, certificate and provisioning profile in Unreal project settings. Create and save a playable map, assign it as the default map, and configure cooking before packaging.
Run: UE_ROOT=/path/to/UE_5.6 bash Scripts/BuildIOS.sh
The script is untested and does not provision signing credentials. Install a correctly signed development build on an authorized device or distribute via TestFlight after configuring App Store distribution. Do not commit signing secrets.
