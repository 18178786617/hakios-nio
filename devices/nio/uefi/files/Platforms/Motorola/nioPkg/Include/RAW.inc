# RAW files from the MOTO Edge S (nio) own bootloader.img FFS (type=02).
# Panel XML and config payloads are NIO's; no Xiaomi panel XML is included.

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  FILE FREEFORM = F780C779-DD7C-47CD-BD1A-5EB414C51704 {
    SECTION UI = "BATTERY.PROVISION"
    SECTION RAW = Binaries/nio/RawFiles/BATTERY.PROVISION
  }

  FILE FREEFORM = 88CA5ABF-D0AC-4093-A68C-0CFAE1EF9635 {
    SECTION UI = "Panel_boe_amoled_wqhd_dsc_cmd.xml"
    SECTION RAW = Binaries/nio/RawFiles/Panel_boe_amoled_wqhd_dsc_cmd.xml
  }

  FILE FREEFORM = D7170685-5965-4B44-9305-37CDB199B9BF {
    SECTION UI = "Panel_nt36672e_fhd_plus_60hz_vid.xml"
    SECTION RAW = Binaries/nio/RawFiles/Panel_nt36672e_fhd_plus_60hz_vid.xml
  }

  FILE FREEFORM = CE2946CF-9FC5-44B6-A499-0D5B4D4D08E2 {
    SECTION UI = "Panel_r66451_fhd_plus_60hz_cmd.xml"
    SECTION RAW = Binaries/nio/RawFiles/Panel_r66451_fhd_plus_60hz_cmd.xml
  }

  FILE FREEFORM = 7C33C94F-0619-4DE0-84A8-B2BCC98245B0 {
    SECTION UI = "Panel_seeya_uoled_1080p_vid.xml"
    SECTION RAW = Binaries/nio/RawFiles/Panel_seeya_uoled_1080p_vid.xml
  }

  FILE FREEFORM = 45FE4B7C-150C-45DA-A021-4BEB2048EC6F {
    SECTION UI = "QcomChargerCfg.cfg"
    SECTION RAW = Binaries/nio/RawFiles/QcomChargerCfg.cfg
  }

  FILE FREEFORM = A1E235DE-E825-4591-9623-C43175811826 {
    SECTION UI = "SecParti.cfg"
    SECTION RAW = Binaries/nio/RawFiles/SecParti.cfg
  }

  FILE FREEFORM = 21E9BDD9-6C3F-4F10-84A5-BBEC322741F1 {
    SECTION UI = "uefipil.cfg"
    SECTION RAW = Binaries/nio/RawFiles/uefipil.cfg
  }

  FILE FREEFORM = DDE58710-41CD-4306-DBFB-3FA90BB1D2DD {
    SECTION UI = "uefiplat.cfg"
    SECTION RAW = Binaries/nio/RawFiles/uefiplat.cfg
  }

!endif
