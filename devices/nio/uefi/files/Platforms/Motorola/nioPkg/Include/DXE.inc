# DXE.inc for the MOTO Edge S (nio), derived from thyme umiPkg and filtered
# against the 108 named modules in NIO's own bootloader.img.
# !!! Paths under Binaries/nio/ still need FILE_GUID verification against
#     Mu-Silicium Binaries/alioth/*.inf before the platform can build. !!!

  INF MdeModulePkg/Core/Dxe/DxeMain.inf
  INF MdeModulePkg/Universal/PCD/Dxe/Pcd.inf
  INF ArmPkg/Drivers/CpuDxe/CpuDxe.inf
  INF MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf
  INF MdeModulePkg/Universal/SecurityStubDxe/SecurityStubDxe.inf

  INF Binaries/nio/QcomPkg/Drivers/TzDxe/ScmDxeLA.inf
  INF Binaries/nio/QcomPkg/Drivers/TzDxe/TzDxeLA.inf

  INF MdeModulePkg/Universal/WatchdogTimerDxe/WatchdogTimer.inf
  INF MdeModulePkg/Universal/CapsuleRuntimeDxe/CapsuleRuntimeDxe.inf
  INF MdeModulePkg/Universal/ReportStatusCodeRouter/RuntimeDxe/ReportStatusCodeRouterRuntimeDxe.inf
  INF MdeModulePkg/Universal/StatusCodeHandler/RuntimeDxe/StatusCodeHandlerRuntimeDxe.inf
  INF MdeModulePkg/Universal/Variable/RuntimeDxe/VariableRuntimeDxe.inf
  INF EmbeddedPkg/EmbeddedMonotonicCounter/EmbeddedMonotonicCounter.inf
  INF EmbeddedPkg/SimpleTextInOutSerial/SimpleTextInOutSerial.inf
  INF MdeModulePkg/Universal/ResetSystemRuntimeDxe/ResetSystemRuntimeDxe.inf
  INF EmbeddedPkg/RealTimeClockRuntimeDxe/RealTimeClockRuntimeDxe.inf
  INF EmbeddedPkg/MetronomeDxe/MetronomeDxe.inf
  INF MdeModulePkg/Universal/PrintDxe/PrintDxe.inf
  INF MdeModulePkg/Universal/DevicePathDxe/DevicePathDxe.inf
  INF MdeModulePkg/Universal/Console/ConPlatformDxe/ConPlatformDxe.inf
  INF MdeModulePkg/Universal/Console/ConSplitterDxe/ConSplitterDxe.inf
  INF MdeModulePkg/Universal/Console/GraphicsConsoleDxe/GraphicsConsoleDxe.inf
  INF MdeModulePkg/Universal/HiiDatabaseDxe/HiiDatabaseDxe.inf

  INF Binaries/nio/QcomPkg/Drivers/EnvDxe/EnvDxe.inf

  INF ArmPkg/Drivers/ArmGicDxe/ArmGicDxe.inf
  INF ArmPkg/Drivers/TimerDxe/TimerDxe.inf

  INF Binaries/nio/QcomPkg/Drivers/ChipInfoDxe/ChipInfoDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/SmemDxe/SmemDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/ULogDxe/ULogDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/NpaDxe/NpaDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/CmdDbDxe/CmdDbDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/PwrUtilsDxe/PwrUtilsDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/RpmhDxe/RpmhDxe.inf
!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
!endif

  INF Binaries/nio/QcomPkg/Drivers/PdcDxe/PdcDxe.inf

  INF MdeModulePkg/Universal/Disk/UnicodeCollation/EnglishDxe/EnglishDxe.inf

# TODO (not matched in NIO bootloader.img):   INF Binaries/nio/QcomPkg/Drivers/DALSYSDxe/DALSYSDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/ClockDxe/ClockDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/VcsDxe/VcsDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/HALIOMMUDxe/HALIOMMUDxe.inf
# TODO (not matched in NIO bootloader.img):   INF Binaries/nio/QcomPkg/Drivers/HWIODxe/HWIODxe.inf
  INF Binaries/nio/QcomPkg/Drivers/GpiDxe/GpiDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/I2CDxe/I2CDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/SPIDxe/SPIDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/SPMIDxe/SPMIDxe.inf
# TODO (not matched in NIO bootloader.img):   INF Binaries/nio/QcomPkg/Drivers/TLMMDxe/TLMMDxe.inf
# TODO (not matched in NIO bootloader.img):   INF Binaries/nio/QcomPkg/Drivers/FeatureEnablerDxe/FeatureEnablerDxe.inf

  # Internal UFS block I/O and GPT partitions for the read-only storage survey.
  # These are the same AArch64 module revisions that the Kona/alioth package
  # names; extract.py copies matching GUIDs from this phone's own XBL.
  INF Binaries/nio/QcomPkg/Drivers/UFSDxe/UFSDxe.inf
  INF Binaries/nio/MdeModulePkg/Universal/Disk/DiskIoDxe/DiskIoDxe.inf
  INF Binaries/nio/MdeModulePkg/Universal/Disk/PartitionDxe/PartitionDxe.inf

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
!else
	INF SiliciumPkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf
!endif

  INF Binaries/nio/QcomPkg/Drivers/PlatformInfoDxe/PlatformInfoDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/ButtonsDxe/ButtonsDxe.inf
# TODO (not matched in NIO bootloader.img):   INF Binaries/nio/QcomPkg/Drivers/PmicDxe/PmicDxeLa.inf
  INF Binaries/nio/QcomPkg/Drivers/ChargerExDxe/ChargerExDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/QcomChargerDxe/QcomChargerDxeLA.inf
  INF Binaries/nio/QcomPkg/Drivers/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/AdcDxe/AdcDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/TsensDxe/TsensDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/LimitsDxe/LimitsDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/DDRInfoDxe/DDRInfoDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf
  INF Binaries/nio/QcomPkg/Drivers/XhciPciEmulationDxe/XhciPciEmulationDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/XhciDxe/XhciDxe.inf

  INF MdeModulePkg/Bus/Usb/UsbBusDxe/UsbBusDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbKbDxe/UsbKbDxe.inf

  INF Binaries/nio/QcomPkg/Drivers/UsbDeviceDxe/UsbDeviceDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/UsbConfigDxe/UsbConfigDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/UsbInitDxe/UsbInitDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/HashDxe/HashDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/CipherDxe/CipherDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/MacDxe/MacDxe.inf
  INF Binaries/nio/QcomPkg/Drivers/RNGDxe/RngDxe.inf

  INF MdeModulePkg/Universal/BdsDxe/BdsDxe.inf

  INF Binaries/nio/QcomPkg/Drivers/ShmBridgeDxe/ShmBridgeDxeLA.inf
