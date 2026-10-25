#!/system/bin/sh
# Wait for boot to settle, then restart the fingerprint HAL so it picks up
# the overlayed OSS libraries.
sleep 5
stop vendor.fingerprint-default
sleep 1
start vendor.fingerprint-default
log -t GoodixOSS "Restarted vendor.fingerprint-default with OSS libs"
