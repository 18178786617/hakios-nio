# DXE.inc for MOTO Edge S (nio): exact GUID-matched INF lines from
# Project-Silicium/Device-Binaries@a1501e0c alioth/*.inf and NIO's own
# bootloader.img (88/91 exact GUID matches). See devices/nio/uefi/nio-inf-guids.json.

  INF MdeModulePkg/Core/Dxe/DxeMain.inf
  INF MdeModulePkg/Universal/PCD/Dxe/Pcd.inf
  INF ArmPkg/Drivers/CpuDxe/CpuDxe.inf
  INF MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf
  INF MdeModulePkg/Universal/SecurityStubDxe/SecurityStubDxe.inf

  INF Binaries/nio/QcomPkg/Drivers/TzDxe/ScmDxeLA.inf  # 2d7a83e3-e343-4ffb-9109-631f2ee11694 ScmDxe
  INF Binaries/nio/QcomPkg/Drivers/TzDxe/TzDxeLA.inf  # 6925fad3-e243-4b69-ad61-3f978c8abc60 TzDxe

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

  INF Binaries/nio/QcomPkg/Drivers/EnvDxe/EnvDxe.inf  # 90a49afd-422f-08ae-9611-e788d3804845 EnvDxe

  INF ArmPkg/Drivers/ArmGicDxe/ArmGicDxe.inf
  INF ArmPkg/Drivers/TimerDxe/TimerDxe.inf

  INF Binaries/nio/QcomPkg/Drivers/ChipInfoDxe/ChipInfoDxe.inf  # 10e193df-9966-44e7-b17c-59dd831e20fc ChipInfo
  INF Binaries/nio/QcomPkg/Drivers/SmemDxe/SmemDxe.inf  # f541d663-4a48-40aa-aabf-ff158ccae34c SmemDxe
  INF Binaries/nio/QcomPkg/Drivers/ULogDxe/ULogDxe.inf  # e43128a8-8692-42b6-8afa-676158578d18 ULogDxe
  INF Binaries/nio/QcomPkg/Drivers/NpaDxe/NpaDxe.inf  # cb29f4d1-7f37-4692-a416-93e82e219711 NpaDxe
  INF Binaries/nio/QcomPkg/Drivers/CmdDbDxe/CmdDbDxe.inf  # aba01ff8-2ccb-4e12-8b2e-cd3f4a742993 CmdDbDxe
  INF Binaries/nio/QcomPkg/Drivers/PwrUtilsDxe/PwrUtilsDxe.inf  # 0401b830-bff9-44a2-a5f6-95734a33c017 PwrUtilsDxe
  INF Binaries/nio/QcomPkg/Drivers/RpmhDxe/RpmhDxe.inf  # cb29f4d1-7f37-4692-a416-93e82e219766 RpmhDxe
!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
!endif

  INF Binaries/nio/QcomPkg/Drivers/PdcDxe/PdcDxe.inf  # b43c22db-6333-490c-872d-0a73439059fd PdcDxe

  INF MdeModulePkg/Universal/Disk/UnicodeCollation/EnglishDxe/EnglishDxe.inf

  INF Binaries/nio/QcomPkg/Drivers/DALSYSDxe/DALSYSDxe.inf  # 8e9bd160-b184-11df-94e2-0800200c9a66 DALSys
  INF Binaries/nio/QcomPkg/Drivers/ClockDxe/ClockDxe.inf  # 4db5dea6-5302-4d1a-8a82-677a683b0d29 ClockDxe
  INF Binaries/nio/QcomPkg/Drivers/VcsDxe/VcsDxe.inf  # 8bd3b475-401a-4b0b-9315-edee61a1eae5 VcsDxe
  INF Binaries/nio/QcomPkg/Drivers/HALIOMMUDxe/HALIOMMUDxe.inf  # 9a00771f-36d4-4dd5-8916-c48ed9b16b86 HALIOMMU
  INF Binaries/nio/QcomPkg/Drivers/HWIODxe/HWIODxe.inf  # af9763a2-033b-4109-8e17-56a98d380c92 HWIODxeDriver
  INF Binaries/nio/QcomPkg/Drivers/GpiDxe/GpiDxe.inf  # 569ea0de-b557-4043-84cf-01103fe516e5 GpiDxe
  INF Binaries/nio/QcomPkg/Drivers/I2CDxe/I2CDxe.inf  # 04de8591-d2b3-4077-bbbe-b12070094eb6 I2C
  INF Binaries/nio/QcomPkg/Drivers/SPIDxe/SPIDxe.inf  # 7a32bd23-f735-4f57-aa1a-447d2fe3be0d SPI
  INF Binaries/nio/QcomPkg/Drivers/SPMIDxe/SPMIDxe.inf  # 2a7b4bef-80cd-49e1-b473-374ba4d673fc SPMI
  INF Binaries/nio/QcomPkg/Drivers/TLMMDxe/TLMMDxe.inf  # 8681cc5a-0df6-441e-b4b8-e915c538f067 DALTLMM
# TODO: no exact GUID match in NIO bootloader.img: INF Binaries/nio/QcomPkg/Drivers/FeatureEnablerDxe/FeatureEnablerDxe.inf

  # Internal UFS block I/O and GPT partitions for the read-only storage survey.
  # These are the same AArch64 module revisions that the Kona/alioth package
  # names; extract.py copies matching GUIDs from this phone's own XBL.
  INF Binaries/nio/QcomPkg/Drivers/UFSDxe/UFSDxe.inf  # 0d35cd8e-97ea-4f9a-96af-0f0d89f76567 UFSDxe
  INF Binaries/nio/MdeModulePkg/Universal/Disk/DiskIoDxe/DiskIoDxe.inf  # 6b38f7b4-ad98-40e9-9093-aca2b5a253c4 DiskIoDxe
  INF Binaries/nio/MdeModulePkg/Universal/Disk/PartitionDxe/PartitionDxe.inf  # 1fa1f39e-feff-4aae-bd7b-38a070a3b609 PartitionDxe

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
!else
	INF SiliciumPkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf
!endif

  INF Binaries/nio/QcomPkg/Drivers/PlatformInfoDxe/PlatformInfoDxe.inf  # b105211b-bbbd-4add-a3b0-d1cf4a52154c PlatformInfoDxeDriver
  INF Binaries/nio/QcomPkg/Drivers/ButtonsDxe/ButtonsDxe.inf  # 5bd181db-0487-4f1a-ae73-820e165611b3 ButtonsDxe
  INF Binaries/nio/QcomPkg/Drivers/PmicDxe/PmicDxeLa.inf  # 5776232e-082d-4b75-9a0e-fe1d13f7a5d9 PmicDxe
  INF Binaries/nio/QcomPkg/Drivers/ChargerExDxe/ChargerExDxe.inf  # 2e3042f3-2bb9-463f-8866-56d75b7c4ab0 ChargerExDxe
  INF Binaries/nio/QcomPkg/Drivers/QcomChargerDxe/QcomChargerDxeLA.inf  # 4bce7f36-428e-4393-99e3-7e0844404dba QcomChargerDxeLA
  INF Binaries/nio/QcomPkg/Drivers/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf  # 11faed4c-b21f-4d88-8e48-c4c28a1e50df UsbPwrCtrlDxe
  INF Binaries/nio/QcomPkg/Drivers/AdcDxe/AdcDxe.inf  # 5a5cb8ca-9382-4e0c-b383-77fb517cd9eb AdcDxe
  INF Binaries/nio/QcomPkg/Drivers/TsensDxe/TsensDxe.inf  # f09ad92e-485c-9cdb-3e05-3385c38f94cc TsensDxe
  INF Binaries/nio/QcomPkg/Drivers/LimitsDxe/LimitsDxe.inf  # f09ad92e-4e91-490f-ab99-e69939b840b2 LimitsDxe
  INF Binaries/nio/QcomPkg/Drivers/DDRInfoDxe/DDRInfoDxe.inf  # 7db0793a-4402-4be1-906e-d0fabad2707e DDRInfoDxe
  INF Binaries/nio/QcomPkg/Drivers/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf  # 94f8a6a7-dc34-4101-88c1-99179cceae83 UsbfnDwc3Dxe
  INF Binaries/nio/QcomPkg/Drivers/XhciPciEmulationDxe/XhciPciEmulationDxe.inf  # beb12bee-f6e1-11e1-9fb8-6c626de4aeb1 XhciPciEmulation
  INF Binaries/nio/QcomPkg/Drivers/XhciDxe/XhciDxe.inf  # b7f50e91-a759-412c-ade4-dcd03e7f7c28 XhciDxe

  INF MdeModulePkg/Bus/Usb/UsbBusDxe/UsbBusDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbKbDxe/UsbKbDxe.inf

  INF Binaries/nio/QcomPkg/Drivers/UsbDeviceDxe/UsbDeviceDxe.inf  # 3299a266-15f0-4346-8318-716336736d3e UsbDeviceDxe
  INF Binaries/nio/QcomPkg/Drivers/UsbConfigDxe/UsbConfigDxe.inf  # cd823a4d-7dec-4531-ae5d-4134fa4127b8 UsbConfigDxe
  INF Binaries/nio/QcomPkg/Drivers/UsbInitDxe/UsbInitDxe.inf  # 0a134f0e-075e-40b3-9c63-3b3906804663 UsbInitDxe
  INF Binaries/nio/QcomPkg/Drivers/HashDxe/HashDxe.inf  # 3adf8dda-1850-44c5-8c63-bb991849bc6f HashDxe
  INF Binaries/nio/QcomPkg/Drivers/CipherDxe/CipherDxe.inf  # 5f0937cd-73f9-445e-b320-bb6fd5d3cbde CipherDxe
  INF Binaries/nio/QcomPkg/Drivers/MacDxe/MacDxe.inf  # 20583a66-3c26-4d9e-9a8c-e2dfa2914015 MacDxe
  INF Binaries/nio/QcomPkg/Drivers/RNGDxe/RngDxe.inf  # b0d3689e-11f8-43c6-8ece-023a29cec35b RngDxe

  INF MdeModulePkg/Universal/BdsDxe/BdsDxe.inf

  INF Binaries/nio/QcomPkg/Drivers/ShmBridgeDxe/ShmBridgeDxeLA.inf  # 9c1eb71f-dd6c-4ed5-9f6a-5cc0ca789f16 ShmBridgeDxe
