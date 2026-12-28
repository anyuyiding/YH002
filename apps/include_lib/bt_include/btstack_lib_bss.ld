
        btstack_bss_start = .;
        *(.bt_stack_bss)
        *(.ble_db_bss)
        *(.ble_sm_bss)
        *(.ble_att_bss)
        *(.ble_gatt_bss)
        *(.btstack_pool)
        *(.app_ble_manage.data.bss)
        *(.app_spp_manage.data.bss)

		/*mesh*/
        BTSTACK_LE_HOST_MESH_BSS_START = .;
        *(.ble_mesh_bss)
        *(.ble_mesh_tinycrypt_bss)
        BTSTACK_LE_HOST_MESH_BSS_SIZE = ABSOLUTE(. - BTSTACK_LE_HOST_MESH_BSS_START);

        /*findmy*/
        . = ALIGN(4);
        _fmna_bss_begin = .;
        *(.fmna_stack_bss)
        *(.fmna_plaform_bss)
        *(.fmna_crypto_bss)
        _fmna_bss_end = .;
        btstack_fmna_bss_size   = _fmna_bss_end - _fmna_bss_begin;

        . = ALIGN(4);
        _gfps_bss_begin = .;
        *(.google_fast_pair.data.bss)
        _gfps_bss_end = .;

        . = ALIGN(4);
        *(.crypto_bss)
        *(.uECC_bss)

        . = ALIGN(4);

        btstack_bss_end = .;

