; A test card with one hunt, an empty star file, a two-part read, and a photo.
; The firmware v1 engine supplied the replies and their CRCs.

.data
cardScript LABEL BYTE

    db      '!GTX 1 HELLO 1', 10, 0
    dd      139, GT_MAGIC, 008000101h, 1, 111, 1, 4096
    db      'proto=1', 10, 'fw=1.1.0', 10, 'device=GhostTrap-Tab5', 10, 'id=TAB5-AABBCCDDEEFF', 10, 'max_chunk='
    db      '4096', 10, 'caps=READONLY,RESUME,PAGINATE,CRC32', 10
    dd      07b4de5afh

    db      '!GTX 2 STATUS', 10, 0
    dd      108, GT_MAGIC, 008000201h, 2, 80, 1, 1
    db      'capture=0', 10, 'sd=1', 10, 'batt_pct=0', 10, 'batt_mv=0', 10, 'sessions=1', 10, 'epoch=1', 10, 'transfer=idle', 10, 'u'
    db      'ptime_s=0', 10
    dd      0e6e7a30ah

    db      '!GTX 3 LIST 0', 10, 0
    dd      83, GT_MAGIC, 008000301h, 3, 55, 1, 0
    db      '00000007', 9, 'GT4', 9, '2026-12-12 23:55:00', 9, '1', 9, '1', 9, '0', 9, 'complete', 9, '0', 9, '4399', 10
    dd      0f5f26f8ch

    db      '!GTX 4 ROOT 0', 10, 0
    dd      85, GT_MAGIC, 008000601h, 4, 57, 1, 0
    db      'R/EVID_1.BMP', 9, 'EVID_1.BMP', 9, '4', 9, '1765583700', 9, '584636BD', 9, 'evid_photo', 10
    dd      03664e012h

    db      '!GTX 5 BYE', 10, 0
    dd      28, GT_MAGIC, 008000801h, 5, 0, 0, 0
    dd      0054e415eh

    db      '!GTX 1 HELLO 1', 10, 0
    dd      139, GT_MAGIC, 008000101h, 1, 111, 1, 4096
    db      'proto=1', 10, 'fw=1.1.0', 10, 'device=GhostTrap-Tab5', 10, 'id=TAB5-AABBCCDDEEFF', 10, 'max_chunk='
    db      '4096', 10, 'caps=READONLY,RESUME,PAGINATE,CRC32', 10
    dd      07b4de5afh

    db      '!GTX 2 STATUS', 10, 0
    dd      108, GT_MAGIC, 008000201h, 2, 80, 1, 1
    db      'capture=0', 10, 'sd=1', 10, 'batt_pct=0', 10, 'batt_mv=0', 10, 'sessions=1', 10, 'epoch=1', 10, 'transfer=idle', 10, 'u'
    db      'ptime_s=0', 10
    dd      0e6e7a30ah

    db      '!GTX 3 SESSION 00000007', 10, 0
    dd      214, GT_MAGIC, 008000401h, 3, 186, 1, 3
    db      'id=00000007', 10, 'log_ver=GT4', 10, 'start=2026-12-12 23:55:00', 10, 'duration_s=1', 10, 'finding'
    db      's=1', 10, 'starred=0', 10, 'status=complete', 10, 'has_log=1', 10, 'has_bak=0', 10, 'has_stars=1', 10, 'has_star'
    db      's_bak=0', 10, 'file_count=3', 10, 'total_bytes=4399', 10, 'epoch=1', 10
    dd      028fedd67h

    db      '!GTX 4 FILES 00000007 0', 10, 0
    dd      248, GT_MAGIC, 008000501h, 4, 220, 1, 0
    db      'S/00000007/LOG.CSV', 9, 'GT/00000007/LOG.CSV', 9, '299', 9, '1765583700', 9, '93517BCF', 9, 'log', 10, 'S/0'
    db      '0000007/STARS.TXT', 9, 'GT/00000007/STARS.TXT', 9, '0', 9, '1765583700', 9, 'A18CDC3B', 9, 'stars', 10, 'S/'
    db      '00000007/M00/00000.WAV', 9, 'GT/00000007/M00/00000.WAV', 9, '4100', 9, '1765583700', 9, 'B7C47'
    db      'A97', 9, 'audio', 10
    dd      0734247d8h

    db      '!GTX 5 READ S/00000007/LOG.CSV 0 4096 93517BCF', 10, 0
    dd      327, GT_MAGIC, 009000701h, 5, 299, 0, 299
    db      'GT4,7,0,2026-12-12 23:55:00,15,45,10,6,8,c413a147', 10, 'elapsed_s,available,'
    db      'sources,sound_dB10,vibration_mg,motion_pct,light_pct,wifi_dB,ble_dB,wi'
    db      'fi_count,ble_count,peak,grid,bmp,wav,findings,cool_C10,warm_C10,spot_C'
    db      '10,distance_mm,emf_mG,crc32', 10, '0,31,1,450,12,0,50,1,1,4,3,20,0,0,1,1,0,0,'
    db      '0,0,0,8a6ba27e', 10, 'END', 10
    dd      0567109a6h

    db      '!GTX 6 READ S/00000007/STARS.TXT 0 4096 A18CDC3B', 10, 0
    dd      28, GT_MAGIC, 009000701h, 6, 0, 0, 0
    dd      0e8bfa821h

    db      '!GTX 7 READ S/00000007/M00/00000.WAV 0 4096 B7C47A97', 10, 0
    dd      4124, GT_MAGIC, 008000701h, 7, 4096, 0, 4100
    db      4096 dup(0a5h)
    dd      07a39d030h

    db      '!GTX 8 READ S/00000007/M00/00000.WAV 4096 4096 B7C47A97', 10, 0
    dd      32, GT_MAGIC, 009000701h, 8, 4, 4096, 4100
    db      0, 255, 10, 1
    dd      090f67e4ch

    db      '!GTX 9 ROOT 0', 10, 0
    dd      85, GT_MAGIC, 008000601h, 9, 57, 1, 0
    db      'R/EVID_1.BMP', 9, 'EVID_1.BMP', 9, '4', 9, '1765583700', 9, '584636BD', 9, 'evid_photo', 10
    dd      07bdd39d2h

    db      '!GTX 10 READ R/EVID_1.BMP 0 4096 584636BD', 10, 0
    dd      32, GT_MAGIC, 009000701h, 10, 4, 0, 4
    db      'BM', 0, 1
    dd      09e380287h

    db      '!GTX 11 LIST 0', 10, 0
    dd      83, GT_MAGIC, 008000301h, 11, 55, 1, 0
    db      '00000007', 9, 'GT4', 9, '2026-12-12 23:55:00', 9, '1', 9, '1', 9, '0', 9, 'complete', 9, '0', 9, '4399', 10
    dd      092898789h

    db      '!GTX 12 STATUS', 10, 0
    dd      108, GT_MAGIC, 008000201h, 12, 80, 1, 1
    db      'capture=0', 10, 'sd=1', 10, 'batt_pct=0', 10, 'batt_mv=0', 10, 'sessions=1', 10, 'epoch=1', 10, 'transfer=busy', 10, 'u'
    db      'ptime_s=0', 10
    dd      0be3b0cb1h

    db      '!GTX 13 BYE', 10, 0
    dd      28, GT_MAGIC, 008000801h, 13, 0, 0, 0
    dd      0765dde11h
replayCardEnd db  0

.code
