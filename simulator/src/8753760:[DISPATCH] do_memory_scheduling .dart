8753760:[DISPATCH] do_memory_scheduling instr_id: 1437884 loads: 1 stores: 0
8754698:[LQ] execute_load instr_id: 1437884 vaddr: 0x7fa7dd173ac8
8754699:[channel] do_add_queue instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 type: LOAD
8755216:[ROB] do_execution instr_id: 1437884 event_cycle: 50846
8757052:[TAG] initiate_tag_check instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 type: LOAD response_requested: true event: 50855
8757054:[channel] do_add_queue instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 type: LOAD
8757055:[TRANSLATE] do_issue_translation instr_id: 1437884 paddr: 0x7fa7dd173ac8 vaddr: 0x7fa7dd173ac8 cycle: LOAD
8757129:[TAG] initiate_tag_check instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 type: LOAD response_requested: true event: 50856
8757131:[cpu7_DTLB] try_hit instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 data: 0x0 set: 3 way: 2 (HIT) type: LOAD cycle: 50856
8757182:[cpu7_L1D] try_hit instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 data: 0x0 set: 43 way: 12 (MISS) type: LOAD cycle: 50856
8757183:[cpu7_L1D] handle_miss instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD local_prefetch: false cycle: 50856
8757184:[channel] do_add_queue instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD
8757570:[TAG] initiate_tag_check instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD response_requested: true event: 50858
8757571:[cpu7_L2C] try_hit instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 data: 0x0 set: 491 way: 16 (MISS) type: LOAD cycle: 50858
8757572:[cpu7_L2C] handle_miss instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD local_prefetch: false cycle: 50858
8757573:[channel] do_add_queue instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD
8794127:[TAG] initiate_tag_check instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD response_requested: true event: 26595
8794128:[LLC_3] try_hit instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 data: 0x0 set: 491 way: 13 (HIT) type: LOAD cycle: 26595
8794270:[cpu7_L2C_MSHR] finish_packet instr_id: 1437884 address: 0x4adda27ac8 data: 0x0 type: LOAD to_finish: 1 event: 51063 current: 51063
8794271:[cpu7_L2C] handle_fill instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 set: 491 way: 2 type: LOAD prefetch_metadata: 0 cycle_enqueued: 50858 cycle: 51063
^C
mw@chicken:~/minjae/ChampSim/test_log$ tail -n 600 ./test.txt
[cpu0_IFETCH] entry:  35 instr_id: 51973731 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_IFETCH] entry:  36 instr_id: 51973740 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_IFETCH] entry:  37 instr_id: 51973741 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989028
[cpu0_IFETCH] entry:  38 instr_id: 51973742 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_IFETCH] entry:  39 instr_id: 51973743 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989029
[cpu0_IFETCH] entry:  40 instr_id: 51973744 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_IFETCH] entry:  41 instr_id: 51973753 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989029
[cpu0_IFETCH] entry:  42 instr_id: 51973754 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_IFETCH] entry:  43 instr_id: 51973755 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_IFETCH] entry:  44 instr_id: 51973756 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989030
[cpu0_IFETCH] entry:  45 instr_id: 51973757 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_IFETCH] entry:  46 instr_id: 51973774 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989030
[cpu0_IFETCH] entry:  47 instr_id: 51973775 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989030
[cpu0_IFETCH] entry:  48 instr_id: 51973776 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_IFETCH] entry:  49 instr_id: 51973777 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_IFETCH] entry:  50 instr_id: 51973778 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_IFETCH] entry:  51 instr_id: 51973787 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_IFETCH] entry:  52 instr_id: 51973788 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989031
[cpu0_IFETCH] entry:  53 instr_id: 51973789 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_IFETCH] entry:  54 instr_id: 51973790 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989032
[cpu0_IFETCH] entry:  55 instr_id: 51973791 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989032
[cpu0_IFETCH] entry:  56 instr_id: 51973808 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989032
[cpu0_IFETCH] entry:  57 instr_id: 51973809 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989032
[cpu0_IFETCH] entry:  58 instr_id: 51973810 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989032
[cpu0_IFETCH] entry:  59 instr_id: 51973811 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989033
[cpu0_IFETCH] entry:  60 instr_id: 51973812 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989033
[cpu0_IFETCH] entry:  61 instr_id: 51973821 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989033
[cpu0_IFETCH] entry:  62 instr_id: 51973822 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989033
[cpu0_IFETCH] entry:  63 instr_id: 51973823 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989033

[cpu0_DECODE] entry:   0 instr_id: 51973512 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989026
[cpu0_DECODE] entry:   1 instr_id: 51973513 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989026
[cpu0_DECODE] entry:   2 instr_id: 51973514 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989027
[cpu0_DECODE] entry:   3 instr_id: 51973523 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989027
[cpu0_DECODE] entry:   4 instr_id: 51973524 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989027
[cpu0_DECODE] entry:   5 instr_id: 51973525 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989027
[cpu0_DECODE] entry:   6 instr_id: 51973526 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989027
[cpu0_DECODE] entry:   7 instr_id: 51973527 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_DECODE] entry:   8 instr_id: 51973544 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_DECODE] entry:   9 instr_id: 51973545 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_DECODE] entry:  10 instr_id: 51973546 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_DECODE] entry:  11 instr_id: 51973547 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989028
[cpu0_DECODE] entry:  12 instr_id: 51973548 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_DECODE] entry:  13 instr_id: 51973557 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989029
[cpu0_DECODE] entry:  14 instr_id: 51973558 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_DECODE] entry:  15 instr_id: 51973559 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989029
[cpu0_DECODE] entry:  16 instr_id: 51973560 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_DECODE] entry:  17 instr_id: 51973561 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_DECODE] entry:  18 instr_id: 51973578 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_DECODE] entry:  19 instr_id: 51973579 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_DECODE] entry:  20 instr_id: 51973580 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_DECODE] entry:  21 instr_id: 51973581 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989030
[cpu0_DECODE] entry:  22 instr_id: 51973582 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989031
[cpu0_DECODE] entry:  23 instr_id: 51973591 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_DECODE] entry:  24 instr_id: 51973592 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_DECODE] entry:  25 instr_id: 51973593 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_DECODE] entry:  26 instr_id: 51973594 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_DECODE] entry:  27 instr_id: 51973595 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989032
[cpu0_DECODE] entry:  28 instr_id: 51973604 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989032
[cpu0_DECODE] entry:  29 instr_id: 51973605 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989032
[cpu0_DECODE] entry:  30 instr_id: 51973606 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989032
[cpu0_DECODE] entry:  31 instr_id: 51973607 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989032

[cpu0_DISPATCH] entry:   0 instr_id: 51973408 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989026
[cpu0_DISPATCH] entry:   1 instr_id: 51973409 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989026
[cpu0_DISPATCH] entry:   2 instr_id: 51973410 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989027
[cpu0_DISPATCH] entry:   3 instr_id: 51973411 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989027
[cpu0_DISPATCH] entry:   4 instr_id: 51973412 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989027
[cpu0_DISPATCH] entry:   5 instr_id: 51973429 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989027
[cpu0_DISPATCH] entry:   6 instr_id: 51973430 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989027
[cpu0_DISPATCH] entry:   7 instr_id: 51973431 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_DISPATCH] entry:   8 instr_id: 51973432 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989028
[cpu0_DISPATCH] entry:   9 instr_id: 51973433 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989028
[cpu0_DISPATCH] entry:  10 instr_id: 51973442 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989028
[cpu0_DISPATCH] entry:  11 instr_id: 51973443 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_DISPATCH] entry:  12 instr_id: 51973444 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989029
[cpu0_DISPATCH] entry:  13 instr_id: 51973445 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_DISPATCH] entry:  14 instr_id: 51973446 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_DISPATCH] entry:  15 instr_id: 51973455 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_DISPATCH] entry:  16 instr_id: 51973456 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989029
[cpu0_DISPATCH] entry:  17 instr_id: 51973457 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_DISPATCH] entry:  18 instr_id: 51973458 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989030
[cpu0_DISPATCH] entry:  19 instr_id: 51973459 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_DISPATCH] entry:  20 instr_id: 51973476 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_DISPATCH] entry:  21 instr_id: 51973477 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_DISPATCH] entry:  22 instr_id: 51973478 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989031
[cpu0_DISPATCH] entry:  23 instr_id: 51973479 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_DISPATCH] entry:  24 instr_id: 51973480 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_DISPATCH] entry:  25 instr_id: 51973489 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_DISPATCH] entry:  26 instr_id: 51973490 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989031
[cpu0_DISPATCH] entry:  27 instr_id: 51973491 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989032
[cpu0_DISPATCH] entry:  28 instr_id: 51973492 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989032
[cpu0_DISPATCH] entry:  29 instr_id: 51973493 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989032
[cpu0_DISPATCH] entry:  30 instr_id: 51973510 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 1 event: 2989032
[cpu0_DISPATCH] entry:  31 instr_id: 51973511 fetched: 2 scheduled: 0 executed: 0 num_reg_dependent: 0 num_mem_ops: 0 event: 2989032

[cpu0_ROB] entry:   0 instr_id: 51970992 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 2988892
[cpu0_ROB] entry:   1 instr_id: 51971001 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988892
[cpu0_ROB] entry:   2 instr_id: 51971002 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988892
[cpu0_ROB] entry:   3 instr_id: 51971003 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988892
[cpu0_ROB] entry:   4 instr_id: 51971004 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988893
[cpu0_ROB] entry:   5 instr_id: 51971005 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988893
[cpu0_ROB] entry:   6 instr_id: 51971014 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988893
[cpu0_ROB] entry:   7 instr_id: 51971015 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988893
[cpu0_ROB] entry:   8 instr_id: 51971016 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988894
[cpu0_ROB] entry:   9 instr_id: 51971017 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988894
[cpu0_ROB] entry:  10 instr_id: 51971018 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988894
[cpu0_ROB] entry:  11 instr_id: 51971035 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988894
[cpu0_ROB] entry:  12 instr_id: 51971036 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988895
[cpu0_ROB] entry:  13 instr_id: 51971037 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988895
[cpu0_ROB] entry:  14 instr_id: 51971038 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988895
[cpu0_ROB] entry:  15 instr_id: 51971039 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988895
[cpu0_ROB] entry:  16 instr_id: 51971048 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988896
[cpu0_ROB] entry:  17 instr_id: 51971049 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988896
[cpu0_ROB] entry:  18 instr_id: 51971050 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988896
[cpu0_ROB] entry:  19 instr_id: 51971051 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988896
[cpu0_ROB] entry:  20 instr_id: 51971052 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988897
[cpu0_ROB] entry:  21 instr_id: 51971069 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988897
[cpu0_ROB] entry:  22 instr_id: 51971070 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988897
[cpu0_ROB] entry:  23 instr_id: 51971071 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988897
[cpu0_ROB] entry:  24 instr_id: 51971072 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988898
[cpu0_ROB] entry:  25 instr_id: 51971073 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988898
[cpu0_ROB] entry:  26 instr_id: 51971082 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988898
[cpu0_ROB] entry:  27 instr_id: 51971083 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988898
[cpu0_ROB] entry:  28 instr_id: 51971084 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988899
[cpu0_ROB] entry:  29 instr_id: 51971085 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988899
[cpu0_ROB] entry:  30 instr_id: 51971086 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988899
[cpu0_ROB] entry:  31 instr_id: 51971103 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988899
[cpu0_ROB] entry:  32 instr_id: 51971104 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988900
[cpu0_ROB] entry:  33 instr_id: 51971105 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988900
[cpu0_ROB] entry:  34 instr_id: 51971106 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988900
[cpu0_ROB] entry:  35 instr_id: 51971107 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988900
[cpu0_ROB] entry:  36 instr_id: 51971116 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988901
[cpu0_ROB] entry:  37 instr_id: 51971117 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988972
[cpu0_ROB] entry:  38 instr_id: 51971118 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988972
[cpu0_ROB] entry:  39 instr_id: 51971119 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988972
[cpu0_ROB] entry:  40 instr_id: 51971120 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988972
[cpu0_ROB] entry:  41 instr_id: 51971137 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988973
[cpu0_ROB] entry:  42 instr_id: 51971138 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988973
[cpu0_ROB] entry:  43 instr_id: 51971139 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988973
[cpu0_ROB] entry:  44 instr_id: 51971140 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988973
[cpu0_ROB] entry:  45 instr_id: 51971141 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988974
[cpu0_ROB] entry:  46 instr_id: 51971150 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988974
[cpu0_ROB] entry:  47 instr_id: 51971151 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988974
[cpu0_ROB] entry:  48 instr_id: 51971152 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988974
[cpu0_ROB] entry:  49 instr_id: 51971153 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988975
[cpu0_ROB] entry:  50 instr_id: 51971154 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988975
[cpu0_ROB] entry:  51 instr_id: 51971163 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988975
[cpu0_ROB] entry:  52 instr_id: 51971164 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988975
[cpu0_ROB] entry:  53 instr_id: 51971165 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988976
[cpu0_ROB] entry:  54 instr_id: 51971166 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988976
[cpu0_ROB] entry:  55 instr_id: 51971167 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988976
[cpu0_ROB] entry:  56 instr_id: 51971184 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988976
[cpu0_ROB] entry:  57 instr_id: 51971185 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988977
[cpu0_ROB] entry:  58 instr_id: 51971186 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988977
[cpu0_ROB] entry:  59 instr_id: 51971187 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988977
[cpu0_ROB] entry:  60 instr_id: 51971188 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988977
[cpu0_ROB] entry:  61 instr_id: 51971197 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988978
[cpu0_ROB] entry:  62 instr_id: 51971198 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988978
[cpu0_ROB] entry:  63 instr_id: 51971199 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988978
[cpu0_ROB] entry:  64 instr_id: 51971200 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988978
[cpu0_ROB] entry:  65 instr_id: 51971201 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988979
[cpu0_ROB] entry:  66 instr_id: 51971218 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988979
[cpu0_ROB] entry:  67 instr_id: 51971219 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988979
[cpu0_ROB] entry:  68 instr_id: 51971220 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988979
[cpu0_ROB] entry:  69 instr_id: 51971221 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988980
[cpu0_ROB] entry:  70 instr_id: 51971222 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988980
[cpu0_ROB] entry:  71 instr_id: 51971231 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988980
[cpu0_ROB] entry:  72 instr_id: 51971232 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988980
[cpu0_ROB] entry:  73 instr_id: 51971233 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988981
[cpu0_ROB] entry:  74 instr_id: 51971234 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988981
[cpu0_ROB] entry:  75 instr_id: 51971235 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988981
[cpu0_ROB] entry:  76 instr_id: 51971252 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988981
[cpu0_ROB] entry:  77 instr_id: 51971253 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988982
[cpu0_ROB] entry:  78 instr_id: 51971254 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988982
[cpu0_ROB] entry:  79 instr_id: 51971255 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988982
[cpu0_ROB] entry:  80 instr_id: 51971256 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988982
[cpu0_ROB] entry:  81 instr_id: 51971265 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988983
[cpu0_ROB] entry:  82 instr_id: 51971266 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988983
[cpu0_ROB] entry:  83 instr_id: 51971267 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988983
[cpu0_ROB] entry:  84 instr_id: 51971268 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988983
[cpu0_ROB] entry:  85 instr_id: 51971269 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988984
[cpu0_ROB] entry:  86 instr_id: 51971286 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988984
[cpu0_ROB] entry:  87 instr_id: 51971287 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988984
[cpu0_ROB] entry:  88 instr_id: 51971288 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988984
[cpu0_ROB] entry:  89 instr_id: 51971289 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988985
[cpu0_ROB] entry:  90 instr_id: 51971290 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988985
[cpu0_ROB] entry:  91 instr_id: 51971299 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988985
[cpu0_ROB] entry:  92 instr_id: 51971300 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988985
[cpu0_ROB] entry:  93 instr_id: 51971301 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988986
[cpu0_ROB] entry:  94 instr_id: 51971302 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988986
[cpu0_ROB] entry:  95 instr_id: 51971303 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988986
[cpu0_ROB] entry:  96 instr_id: 51971312 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988986
[cpu0_ROB] entry:  97 instr_id: 51971313 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988987
[cpu0_ROB] entry:  98 instr_id: 51971314 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988987
[cpu0_ROB] entry:  99 instr_id: 51971315 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988987
[cpu0_ROB] entry: 100 instr_id: 51971316 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988987
[cpu0_ROB] entry: 101 instr_id: 51971333 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988988
[cpu0_ROB] entry: 102 instr_id: 51971334 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988988
[cpu0_ROB] entry: 103 instr_id: 51971335 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988988
[cpu0_ROB] entry: 104 instr_id: 51971336 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988988
[cpu0_ROB] entry: 105 instr_id: 51971337 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988989
[cpu0_ROB] entry: 106 instr_id: 51971346 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988989
[cpu0_ROB] entry: 107 instr_id: 51971347 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988989
[cpu0_ROB] entry: 108 instr_id: 51971348 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988989
[cpu0_ROB] entry: 109 instr_id: 51971349 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988990
[cpu0_ROB] entry: 110 instr_id: 51971350 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988990
[cpu0_ROB] entry: 111 instr_id: 51971367 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988990
[cpu0_ROB] entry: 112 instr_id: 51971368 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988990
[cpu0_ROB] entry: 113 instr_id: 51971369 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988991
[cpu0_ROB] entry: 114 instr_id: 51971370 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988991
[cpu0_ROB] entry: 115 instr_id: 51971371 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988991
[cpu0_ROB] entry: 116 instr_id: 51971380 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988991
[cpu0_ROB] entry: 117 instr_id: 51971381 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988992
[cpu0_ROB] entry: 118 instr_id: 51971382 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988992
[cpu0_ROB] entry: 119 instr_id: 51971383 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988992
[cpu0_ROB] entry: 120 instr_id: 51971384 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988992
[cpu0_ROB] entry: 121 instr_id: 51971401 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988993
[cpu0_ROB] entry: 122 instr_id: 51971402 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988993
[cpu0_ROB] entry: 123 instr_id: 51971403 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988993
[cpu0_ROB] entry: 124 instr_id: 51971404 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988993
[cpu0_ROB] entry: 125 instr_id: 51971405 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988994
[cpu0_ROB] entry: 126 instr_id: 51971414 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988994
[cpu0_ROB] entry: 127 instr_id: 51971415 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988994
[cpu0_ROB] entry: 128 instr_id: 51971416 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988994
[cpu0_ROB] entry: 129 instr_id: 51971417 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988995
[cpu0_ROB] entry: 130 instr_id: 51971418 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988995
[cpu0_ROB] entry: 131 instr_id: 51971435 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988995
[cpu0_ROB] entry: 132 instr_id: 51971436 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988995
[cpu0_ROB] entry: 133 instr_id: 51971437 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988996
[cpu0_ROB] entry: 134 instr_id: 51971438 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988996
[cpu0_ROB] entry: 135 instr_id: 51971439 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988996
[cpu0_ROB] entry: 136 instr_id: 51971448 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988996
[cpu0_ROB] entry: 137 instr_id: 51971449 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988997
[cpu0_ROB] entry: 138 instr_id: 51971450 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988997
[cpu0_ROB] entry: 139 instr_id: 51971451 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988997
[cpu0_ROB] entry: 140 instr_id: 51971452 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988997
[cpu0_ROB] entry: 141 instr_id: 51971461 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988998
[cpu0_ROB] entry: 142 instr_id: 51971462 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988998
[cpu0_ROB] entry: 143 instr_id: 51971463 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988998
[cpu0_ROB] entry: 144 instr_id: 51971464 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988998
[cpu0_ROB] entry: 145 instr_id: 51971465 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988999
[cpu0_ROB] entry: 146 instr_id: 51971482 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988999
[cpu0_ROB] entry: 147 instr_id: 51971483 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988999
[cpu0_ROB] entry: 148 instr_id: 51971484 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2988999
[cpu0_ROB] entry: 149 instr_id: 51971485 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989000
[cpu0_ROB] entry: 150 instr_id: 51971486 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989000
[cpu0_ROB] entry: 151 instr_id: 51971495 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989000
[cpu0_ROB] entry: 152 instr_id: 51971496 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989000
[cpu0_ROB] entry: 153 instr_id: 51971497 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989001
[cpu0_ROB] entry: 154 instr_id: 51971498 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989001
[cpu0_ROB] entry: 155 instr_id: 51971499 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989001
[cpu0_ROB] entry: 156 instr_id: 51971516 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989001
[cpu0_ROB] entry: 157 instr_id: 51971525 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989002
[cpu0_ROB] entry: 158 instr_id: 51971526 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989002
[cpu0_ROB] entry: 159 instr_id: 51971575 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989002
[cpu0_ROB] entry: 160 instr_id: 51971576 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989002
[cpu0_ROB] entry: 161 instr_id: 51971577 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989003
[cpu0_ROB] entry: 162 instr_id: 51971586 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989003
[cpu0_ROB] entry: 163 instr_id: 51971587 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989003
[cpu0_ROB] entry: 164 instr_id: 51971588 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989003
[cpu0_ROB] entry: 165 instr_id: 51971589 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989004
[cpu0_ROB] entry: 166 instr_id: 51971590 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989004
[cpu0_ROB] entry: 167 instr_id: 51971607 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989004
[cpu0_ROB] entry: 168 instr_id: 51971608 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989004
[cpu0_ROB] entry: 169 instr_id: 51971609 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989005
[cpu0_ROB] entry: 170 instr_id: 51971610 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989005
[cpu0_ROB] entry: 171 instr_id: 51971611 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989005
[cpu0_ROB] entry: 172 instr_id: 51971620 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989005
[cpu0_ROB] entry: 173 instr_id: 51971621 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989006
[cpu0_ROB] entry: 174 instr_id: 51971622 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989006
[cpu0_ROB] entry: 175 instr_id: 51971623 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989006
[cpu0_ROB] entry: 176 instr_id: 51971624 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989006
[cpu0_ROB] entry: 177 instr_id: 51972833 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989007
[cpu0_ROB] entry: 178 instr_id: 51972834 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989007
[cpu0_ROB] entry: 179 instr_id: 51972835 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989007
[cpu0_ROB] entry: 180 instr_id: 51972836 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989007
[cpu0_ROB] entry: 181 instr_id: 51972837 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989008
[cpu0_ROB] entry: 182 instr_id: 51972846 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989008
[cpu0_ROB] entry: 183 instr_id: 51972847 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989008
[cpu0_ROB] entry: 184 instr_id: 51972848 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989008
[cpu0_ROB] entry: 185 instr_id: 51972849 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989009
[cpu0_ROB] entry: 186 instr_id: 51972850 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989009
[cpu0_ROB] entry: 187 instr_id: 51972859 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989009
[cpu0_ROB] entry: 188 instr_id: 51972860 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989009
[cpu0_ROB] entry: 189 instr_id: 51972861 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989010
[cpu0_ROB] entry: 190 instr_id: 51972862 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989010
[cpu0_ROB] entry: 191 instr_id: 51972863 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989010
[cpu0_ROB] entry: 192 instr_id: 51972880 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989010
[cpu0_ROB] entry: 193 instr_id: 51972881 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989011
[cpu0_ROB] entry: 194 instr_id: 51972882 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989011
[cpu0_ROB] entry: 195 instr_id: 51972883 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989011
[cpu0_ROB] entry: 196 instr_id: 51972884 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989011
[cpu0_ROB] entry: 197 instr_id: 51972893 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989012
[cpu0_ROB] entry: 198 instr_id: 51972894 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989012
[cpu0_ROB] entry: 199 instr_id: 51972895 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989012
[cpu0_ROB] entry: 200 instr_id: 51972896 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989012
[cpu0_ROB] entry: 201 instr_id: 51972897 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989013
[cpu0_ROB] entry: 202 instr_id: 51972914 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989013
[cpu0_ROB] entry: 203 instr_id: 51972915 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989013
[cpu0_ROB] entry: 204 instr_id: 51972916 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989013
[cpu0_ROB] entry: 205 instr_id: 51972917 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989014
[cpu0_ROB] entry: 206 instr_id: 51972918 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989014
[cpu0_ROB] entry: 207 instr_id: 51972927 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989014
[cpu0_ROB] entry: 208 instr_id: 51972928 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989014
[cpu0_ROB] entry: 209 instr_id: 51972929 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989015
[cpu0_ROB] entry: 210 instr_id: 51972930 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989015
[cpu0_ROB] entry: 211 instr_id: 51972931 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989015
[cpu0_ROB] entry: 212 instr_id: 51972948 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989015
[cpu0_ROB] entry: 213 instr_id: 51972949 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989016
[cpu0_ROB] entry: 214 instr_id: 51972950 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989016
[cpu0_ROB] entry: 215 instr_id: 51972951 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989016
[cpu0_ROB] entry: 216 instr_id: 51972952 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989016
[cpu0_ROB] entry: 217 instr_id: 51972961 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989017
[cpu0_ROB] entry: 218 instr_id: 51972962 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989017
[cpu0_ROB] entry: 219 instr_id: 51972963 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989017
[cpu0_ROB] entry: 220 instr_id: 51972964 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989017
[cpu0_ROB] entry: 221 instr_id: 51972965 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989018
[cpu0_ROB] entry: 222 instr_id: 51972982 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989018
[cpu0_ROB] entry: 223 instr_id: 51972983 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989018
[cpu0_ROB] entry: 224 instr_id: 51972984 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989018
[cpu0_ROB] entry: 225 instr_id: 51972985 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989019
[cpu0_ROB] entry: 226 instr_id: 51972986 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989019
[cpu0_ROB] entry: 227 instr_id: 51972995 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989019
[cpu0_ROB] entry: 228 instr_id: 51972996 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989019
[cpu0_ROB] entry: 229 instr_id: 51972997 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989020
[cpu0_ROB] entry: 230 instr_id: 51972998 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989020
[cpu0_ROB] entry: 231 instr_id: 51972999 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989020
[cpu0_ROB] entry: 232 instr_id: 51973008 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989020
[cpu0_ROB] entry: 233 instr_id: 51973009 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989021
[cpu0_ROB] entry: 234 instr_id: 51973010 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989021
[cpu0_ROB] entry: 235 instr_id: 51973011 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989021
[cpu0_ROB] entry: 236 instr_id: 51973012 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989021
[cpu0_ROB] entry: 237 instr_id: 51973029 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989022
[cpu0_ROB] entry: 238 instr_id: 51973030 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989022
[cpu0_ROB] entry: 239 instr_id: 51973031 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989022
[cpu0_ROB] entry: 240 instr_id: 51973032 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989022
[cpu0_ROB] entry: 241 instr_id: 51973033 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989023
[cpu0_ROB] entry: 242 instr_id: 51973042 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989023
[cpu0_ROB] entry: 243 instr_id: 51973043 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989023
[cpu0_ROB] entry: 244 instr_id: 51973044 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989023
[cpu0_ROB] entry: 245 instr_id: 51973045 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989024
[cpu0_ROB] entry: 246 instr_id: 51973046 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989024
[cpu0_ROB] entry: 247 instr_id: 51973063 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989024
[cpu0_ROB] entry: 248 instr_id: 51973064 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989024
[cpu0_ROB] entry: 249 instr_id: 51973065 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989025
[cpu0_ROB] entry: 250 instr_id: 51973066 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989025
[cpu0_ROB] entry: 251 instr_id: 51973067 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989025
[cpu0_ROB] entry: 252 instr_id: 51973076 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989025
[cpu0_ROB] entry: 253 instr_id: 51973077 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989026
[cpu0_ROB] entry: 254 instr_id: 51973078 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989026
[cpu0_ROB] entry: 255 instr_id: 51973079 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989026
[cpu0_ROB] entry: 256 instr_id: 51973080 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989026
[cpu0_ROB] entry: 257 instr_id: 51973097 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989027
[cpu0_ROB] entry: 258 instr_id: 51973098 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989027
[cpu0_ROB] entry: 259 instr_id: 51973099 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989027
[cpu0_ROB] entry: 260 instr_id: 51973100 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989027
[cpu0_ROB] entry: 261 instr_id: 51973101 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_ROB] entry: 262 instr_id: 51973110 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_ROB] entry: 263 instr_id: 51973111 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_ROB] entry: 264 instr_id: 51973112 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989028
[cpu0_ROB] entry: 265 instr_id: 51973113 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_ROB] entry: 266 instr_id: 51973114 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_ROB] entry: 267 instr_id: 51973131 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_ROB] entry: 268 instr_id: 51973132 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989029
[cpu0_ROB] entry: 269 instr_id: 51973133 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_ROB] entry: 270 instr_id: 51973134 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_ROB] entry: 271 instr_id: 51973135 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_ROB] entry: 272 instr_id: 51973144 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989030
[cpu0_ROB] entry: 273 instr_id: 51973145 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_ROB] entry: 274 instr_id: 51973146 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_ROB] entry: 275 instr_id: 51973147 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_ROB] entry: 276 instr_id: 51973148 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989031
[cpu0_ROB] entry: 277 instr_id: 51973157 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989032
[cpu0_ROB] entry: 278 instr_id: 51973158 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989032
[cpu0_ROB] entry: 279 instr_id: 51973159 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989032
[cpu0_ROB] entry: 280 instr_id: 51973160 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989032
[cpu0_ROB] entry: 281 instr_id: 51973161 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989033
[cpu0_ROB] entry: 282 instr_id: 51973178 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989033
[cpu0_ROB] entry: 283 instr_id: 51973179 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989033
[cpu0_ROB] entry: 284 instr_id: 51973180 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989033
[cpu0_ROB] entry: 285 instr_id: 51973181 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989034
[cpu0_ROB] entry: 286 instr_id: 51973182 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989034
[cpu0_ROB] entry: 287 instr_id: 51973191 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989034
[cpu0_ROB] entry: 288 instr_id: 51973192 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989034
[cpu0_ROB] entry: 289 instr_id: 51973193 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989035
[cpu0_ROB] entry: 290 instr_id: 51973194 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989035
[cpu0_ROB] entry: 291 instr_id: 51973195 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989035
[cpu0_ROB] entry: 292 instr_id: 51973212 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989035
[cpu0_ROB] entry: 293 instr_id: 51973213 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989036
[cpu0_ROB] entry: 294 instr_id: 51973214 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989036
[cpu0_ROB] entry: 295 instr_id: 51973215 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989036
[cpu0_ROB] entry: 296 instr_id: 51973216 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989036
[cpu0_ROB] entry: 297 instr_id: 51973225 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989037
[cpu0_ROB] entry: 298 instr_id: 51973226 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989037
[cpu0_ROB] entry: 299 instr_id: 51973227 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989037
[cpu0_ROB] entry: 300 instr_id: 51973228 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989037
[cpu0_ROB] entry: 301 instr_id: 51973229 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989038
[cpu0_ROB] entry: 302 instr_id: 51973246 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989038
[cpu0_ROB] entry: 303 instr_id: 51973247 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989038
[cpu0_ROB] entry: 304 instr_id: 51973248 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989038
[cpu0_ROB] entry: 305 instr_id: 51973249 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989039
[cpu0_ROB] entry: 306 instr_id: 51973250 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989039
[cpu0_ROB] entry: 307 instr_id: 51973259 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989039
[cpu0_ROB] entry: 308 instr_id: 51973260 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989039
[cpu0_ROB] entry: 309 instr_id: 51973261 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989040
[cpu0_ROB] entry: 310 instr_id: 51973262 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989040
[cpu0_ROB] entry: 311 instr_id: 51973263 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989040
[cpu0_ROB] entry: 312 instr_id: 51973280 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989040
[cpu0_ROB] entry: 313 instr_id: 51973281 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989041
[cpu0_ROB] entry: 314 instr_id: 51973282 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989041
[cpu0_ROB] entry: 315 instr_id: 51973283 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989041
[cpu0_ROB] entry: 316 instr_id: 51973284 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989041
[cpu0_ROB] entry: 317 instr_id: 51973293 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989042
[cpu0_ROB] entry: 318 instr_id: 51973294 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989042
[cpu0_ROB] entry: 319 instr_id: 51973295 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989042
[cpu0_ROB] entry: 320 instr_id: 51973296 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989042
[cpu0_ROB] entry: 321 instr_id: 51973297 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989043
[cpu0_ROB] entry: 322 instr_id: 51973306 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989043
[cpu0_ROB] entry: 323 instr_id: 51973307 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989043
[cpu0_ROB] entry: 324 instr_id: 51973308 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989043
[cpu0_ROB] entry: 325 instr_id: 51973309 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989044
[cpu0_ROB] entry: 326 instr_id: 51973310 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989044
[cpu0_ROB] entry: 327 instr_id: 51973327 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989044
[cpu0_ROB] entry: 328 instr_id: 51973328 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989044
[cpu0_ROB] entry: 329 instr_id: 51973329 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989045
[cpu0_ROB] entry: 330 instr_id: 51973330 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989045
[cpu0_ROB] entry: 331 instr_id: 51973331 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989045
[cpu0_ROB] entry: 332 instr_id: 51973340 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989045
[cpu0_ROB] entry: 333 instr_id: 51973341 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989046
[cpu0_ROB] entry: 334 instr_id: 51973342 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989046
[cpu0_ROB] entry: 335 instr_id: 51973343 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989046
[cpu0_ROB] entry: 336 instr_id: 51973344 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989046
[cpu0_ROB] entry: 337 instr_id: 51973361 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989047
[cpu0_ROB] entry: 338 instr_id: 51973362 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989047
[cpu0_ROB] entry: 339 instr_id: 51973363 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989047
[cpu0_ROB] entry: 340 instr_id: 51973364 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989047
[cpu0_ROB] entry: 341 instr_id: 51973365 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989048
[cpu0_ROB] entry: 342 instr_id: 51973374 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989048
[cpu0_ROB] entry: 343 instr_id: 51973375 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989048
[cpu0_ROB] entry: 344 instr_id: 51973376 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989048
[cpu0_ROB] entry: 345 instr_id: 51973377 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989049
[cpu0_ROB] entry: 346 instr_id: 51973378 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989049
[cpu0_ROB] entry: 347 instr_id: 51973395 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989049
[cpu0_ROB] entry: 348 instr_id: 51973396 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989049
[cpu0_ROB] entry: 349 instr_id: 51973397 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989050
[cpu0_ROB] entry: 350 instr_id: 51973398 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989050
[cpu0_ROB] entry: 351 instr_id: 51973399 fetched: 2 scheduled: 2 executed: 2 num_reg_dependent: 0 num_mem_ops: 0 event: 2989050

[cpu0_LQ] entry:   0 empty
[cpu0_LQ] entry:   1 empty
[cpu0_LQ] entry:   2 empty
[cpu0_LQ] entry:   3 empty
[cpu0_LQ] entry:   4 empty
[cpu0_LQ] entry:   5 empty
[cpu0_LQ] entry:   6 empty
[cpu0_LQ] entry:   7 empty
[cpu0_LQ] entry:   8 empty
[cpu0_LQ] entry:   9 empty
[cpu0_LQ] entry:  10 empty
[cpu0_LQ] entry:  11 empty
[cpu0_LQ] entry:  12 empty
[cpu0_LQ] entry:  13 empty
[cpu0_LQ] entry:  14 empty
[cpu0_LQ] entry:  15 empty
[cpu0_LQ] entry:  16 empty
[cpu0_LQ] entry:  17 empty
[cpu0_LQ] entry:  18 empty
[cpu0_LQ] entry:  19 empty
[cpu0_LQ] entry:  20 empty
[cpu0_LQ] entry:  21 empty
[cpu0_LQ] entry:  22 empty
[cpu0_LQ] entry:  23 empty
[cpu0_LQ] entry:  24 empty
[cpu0_LQ] entry:  25 empty
[cpu0_LQ] entry:  26 empty
[cpu0_LQ] entry:  27 empty
[cpu0_LQ] entry:  28 empty
[cpu0_LQ] entry:  29 empty
[cpu0_LQ] entry:  30 empty
[cpu0_LQ] entry:  31 empty
[cpu0_LQ] entry:  32 empty
[cpu0_LQ] entry:  33 empty
[cpu0_LQ] entry:  34 empty
[cpu0_LQ] entry:  35 empty
[cpu0_LQ] entry:  36 empty
[cpu0_LQ] entry:  37 empty
[cpu0_LQ] entry:  38 empty
[cpu0_LQ] entry:  39 empty
[cpu0_LQ] entry:  40 empty
[cpu0_LQ] entry:  41 empty
[cpu0_LQ] entry:  42 empty
[cpu0_LQ] entry:  43 empty
[cpu0_LQ] entry:  44 empty
[cpu0_LQ] entry:  45 empty
[cpu0_LQ] entry:  46 empty
[cpu0_LQ] entry:  47 empty
[cpu0_LQ] entry:  48 empty
[cpu0_LQ] entry:  49 empty
[cpu0_LQ] entry:  50 empty
[cpu0_LQ] entry:  51 empty
[cpu0_LQ] entry:  52 empty
[cpu0_LQ] entry:  53 empty
[cpu0_LQ] entry:  54 empty
[cpu0_LQ] entry:  55 empty
[cpu0_LQ] entry:  56 empty
[cpu0_LQ] entry:  57 empty
[cpu0_LQ] entry:  58 empty
[cpu0_LQ] entry:  59 empty
[cpu0_LQ] entry:  60 empty
[cpu0_LQ] entry:  61 empty
[cpu0_LQ] entry:  62 empty
[cpu0_LQ] entry:  63 empty
[cpu0_LQ] entry:  64 empty
[cpu0_LQ] entry:  65 empty
[cpu0_LQ] entry:  66 empty
[cpu0_LQ] entry:  67 empty
[cpu0_LQ] entry:  68 empty
[cpu0_LQ] entry:  69 empty
[cpu0_LQ] entry:  70 empty
[cpu0_LQ] entry:  71 empty
[cpu0_LQ] entry:  72 empty
[cpu0_LQ] entry:  73 empty
[cpu0_LQ] entry:  74 empty
[cpu0_LQ] entry:  75 empty
[cpu0_LQ] entry:  76 empty
[cpu0_LQ] entry:  77 empty
[cpu0_LQ] entry:  78 empty
[cpu0_LQ] entry:  79 empty
[cpu0_LQ] entry:  80 empty
[cpu0_LQ] entry:  81 empty
[cpu0_LQ] entry:  82 empty
[cpu0_LQ] entry:  83 empty
[cpu0_LQ] entry:  84 empty
[cpu0_LQ] entry:  85 empty
[cpu0_LQ] entry:  86 empty
[cpu0_LQ] entry:  87 empty
[cpu0_LQ] entry:  88 empty
[cpu0_LQ] entry:  89 empty
[cpu0_LQ] entry:  90 empty
[cpu0_LQ] entry:  91 empty
[cpu0_LQ] entry:  92 empty
[cpu0_LQ] entry:  93 empty
[cpu0_LQ] entry:  94 empty
[cpu0_LQ] entry:  95 empty
[cpu0_LQ] entry:  96 empty
[cpu0_LQ] entry:  97 empty
[cpu0_LQ] entry:  98 empty
[cpu0_LQ] entry:  99 empty
[cpu0_LQ] entry: 100 empty
[cpu0_LQ] entry: 101 empty
[cpu0_LQ] entry: 102 empty
[cpu0_LQ] entry: 103 empty
[cpu0_LQ] entry: 104 empty
[cpu0_LQ] entry: 105 empty
[cpu0_LQ] entry: 106 empty
[cpu0_LQ] entry: 107 instr_id: 51970992 address: 0x7fa73bd1c5d8 fetch_issued: true event_cycle: 2988892 waits on -
[cpu0_LQ] entry: 108 empty
[cpu0_LQ] entry: 109 empty
[cpu0_LQ] entry: 110 empty
[cpu0_LQ] entry: 111 empty
[cpu0_LQ] entry: 112 empty
[cpu0_LQ] entry: 113 empty
[cpu0_LQ] entry: 114 empty
[cpu0_LQ] entry: 115 empty
[cpu0_LQ] entry: 116 empty
[cpu0_LQ] entry: 117 empty
[cpu0_LQ] entry: 118 empty
[cpu0_LQ] entry: 119 empty
[cpu0_LQ] entry: 120 empty
[cpu0_LQ] entry: 121 empty
[cpu0_LQ] entry: 122 empty
[cpu0_LQ] entry: 123 empty
[cpu0_LQ] entry: 124 empty
[cpu0_LQ] entry: 125 empty
[cpu0_LQ] entry: 126 empty
[cpu0_LQ] entry: 127 empty

[cpu0_SQ] entry:   0 instr_id: 51971082 address: 0x7fa5f43a70f0 fetch_issued: true event_cycle: 2988898 LQ waiting: []
[cpu0_SQ] entry:   1 instr_id: 51971139 address: 0x7fa5b548c5f0 fetch_issued: true event_cycle: 2988973 LQ waiting: []
[cpu0_SQ] entry:   2 instr_id: 51971165 address: 0x7fa5b548c600 fetch_issued: true event_cycle: 2988976 LQ waiting: []
[cpu0_SQ] entry:   3 instr_id: 51971232 address: 0x7fa5b548c608 fetch_issued: true event_cycle: 2988980 LQ waiting: []
[cpu0_SQ] entry:   4 instr_id: 51971402 address: 0x7fa5dec4e868 fetch_issued: true event_cycle: 2988993 LQ waiting: []
[cpu0_SQ] entry:   5 instr_id: 51971403 address: 0x7fa61cfca398 fetch_issued: true event_cycle: 2988993 LQ waiting: []
[cpu0_SQ] entry:   6 instr_id: 51971417 address: 0x7fa5b548c640 fetch_issued: true event_cycle: 2988995 LQ waiting: []
[cpu0_SQ] entry:   7 instr_id: 51971450 address: 0x7fa5b548c650 fetch_issued: true event_cycle: 2988997 LQ waiting: []
[cpu0_SQ] entry:   8 instr_id: 51971588 address: 0x7fa510a36250 fetch_issued: true event_cycle: 2989003 LQ waiting: []
[cpu0_SQ] entry:   9 instr_id: 51971607 address: 0x7fa61cfca400 fetch_issued: true event_cycle: 2989004 LQ waiting: []
[cpu0_SQ] entry:  10 instr_id: 51971624 address: 0x7fa5b548c678 fetch_issued: true event_cycle: 2989006 LQ waiting: []
[cpu0_SQ] entry:  11 instr_id: 51972834 address: 0x7fa5b548c6e0 fetch_issued: true event_cycle: 2989007 LQ waiting: []
[cpu0_SQ] entry:  12 instr_id: 51972860 address: 0x7fa5b548c6f0 fetch_issued: true event_cycle: 2989009 LQ waiting: []
[cpu0_SQ] entry:  13 instr_id: 51972952 address: 0x7fa510a36240 fetch_issued: true event_cycle: 2989016 LQ waiting: []
[cpu0_SQ] entry:  14 instr_id: 51972963 address: 0x7fa5cb5b8190 fetch_issued: true event_cycle: 2989017 LQ waiting: []
[cpu0_SQ] entry:  15 instr_id: 51972964 address: 0x7fa5cb5b8170 fetch_issued: true event_cycle: 2989017 LQ waiting: []
[cpu0_SQ] entry:  16 instr_id: 51972965 address: 0x7fa5f43a7240 fetch_issued: true event_cycle: 2989018 LQ waiting: []
[cpu0_SQ] entry:  17 instr_id: 51972999 address: 0x7fa5b548c718 fetch_issued: true event_cycle: 2989020 LQ waiting: []
[cpu0_SQ] entry:  18 instr_id: 51973112 address: 0x7fa5b548c730 fetch_issued: true event_cycle: 2989028 LQ waiting: []
[cpu0_SQ] entry:  19 instr_id: 51973283 address: 0x7fa656cd0750 fetch_issued: true event_cycle: 2989041 LQ waiting: []
[cpu0_SQ] entry:  20 instr_id: 51973293 address: 0x7fa656cd0760 fetch_issued: true event_cycle: 2989042 LQ waiting: []
[cpu0_SQ] entry:  mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "51970992" ./test.txt
177746852:[DISPATCH] do_memory_scheduling instr_id: 51970992 loads: 1 stores: 0
177746890:[LQ] execute_load instr_id: 51970992 vaddr: 0x7fa73bd1c5d8
177746891:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748008:[ROB] do_execution instr_id: 51970992 event_cycle: 2988892
177748484:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988912
177748485:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748486:[TRANSLATE] do_issue_translation instr_id: 51970992 paddr: 0x7fa73bd1c5d8 vaddr: 0x7fa73bd1c5d8 cycle: LOAD
177748511:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988913
177748512:[cpu0_DTLB] try_hit instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 12 way: 2 (HIT) type: LOAD cycle: 2988913
177748524:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988914
177748646:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988919
177748647:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988919
177748648:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD FULL
177748663:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988920
177748664:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988920
177748665:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177749082:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988953
177749083:[cpu0_L2C] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 1431 way: 2 (HIT) type: LOAD cycle: 2988953
177760641:[cpu0_ROB] entry:   0 instr_id: 51970992 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 2988892
177761101:[cpu0_LQ] entry: 107 instr_id: 51970992 address: 0x7fa73bd1c5d8 fetch_issued: true event_cycle: 2988892 waits on -
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "5^C70992" ./test.txt
mw@chicken:~/minjae/ChampSim/test_log$ mv test.txt sp_debug.txt
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "51970992" ./sp_debug.txt
177746852:[DISPATCH] do_memory_scheduling instr_id: 51970992 loads: 1 stores: 0
177746890:[LQ] execute_load instr_id: 51970992 vaddr: 0x7fa73bd1c5d8
177746891:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748008:[ROB] do_execution instr_id: 51970992 event_cycle: 2988892
177748484:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988912
177748485:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748486:[TRANSLATE] do_issue_translation instr_id: 51970992 paddr: 0x7fa73bd1c5d8 vaddr: 0x7fa73bd1c5d8 cycle: LOAD
177748511:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988913
177748512:[cpu0_DTLB] try_hit instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 12 way: 2 (HIT) type: LOAD cycle: 2988913
177748524:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988914
177748646:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988919
177748647:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988919
177748648:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD FULL
177748663:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988920
177748664:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988920
177748665:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177749082:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988953
177749083:[cpu0_L2C] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 1431 way: 2 (HIT) type: LOAD cycle: 2988953
177760641:[cpu0_ROB] entry:   0 instr_id: 51970992 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 2988892
177761101:[cpu0_LQ] entry: 107 instr_id: 51970992 address: 0x7fa73bd1c5d8 fetch_issued: true event_cycle: 2988892 waits on -
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "51970992" ./sp^Cebug.txt
mw@chicken:~/minjae/ChampSim/test_log$ mv test.txt debug_sp.txt
mv: cannot stat 'test.txt': No such file or directory
mw@chicken:~/minjae/ChampSim/test_log$ mv sp_debug.txt debug_sp.txt
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "51970992" ./sp_debug.txt
grep: ./sp_debug.txt: No such file or directory
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "51970992" ./debug_sp.txt
177746852:[DISPATCH] do_memory_scheduling instr_id: 51970992 loads: 1 stores: 0
177746890:[LQ] execute_load instr_id: 51970992 vaddr: 0x7fa73bd1c5d8
177746891:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748008:[ROB] do_execution instr_id: 51970992 event_cycle: 2988892
177748484:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988912
177748485:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748486:[TRANSLATE] do_issue_translation instr_id: 51970992 paddr: 0x7fa73bd1c5d8 vaddr: 0x7fa73bd1c5d8 cycle: LOAD
177748511:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988913
177748512:[cpu0_DTLB] try_hit instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 12 way: 2 (HIT) type: LOAD cycle: 2988913
177748524:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988914
177748646:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988919
177748647:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988919
177748648:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD FULL
177748663:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988920
177748664:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988920
177748665:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177749082:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988953
177749083:[cpu0_L2C] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 1431 way: 2 (HIT) type: LOAD cycle: 2988953
177760641:[cpu0_ROB] entry:   0 instr_id: 51970992 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 2988892
177761101:[cpu0_LQ] entry: 107 instr_id: 51970992 address: 0x7fa73bd1c5d8 fetch_issued: true event_cycle: 2988892 waits on -

mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "51970992" ./debug_sp.txt
177746852:[DISPATCH] do_memory_scheduling instr_id: 51970992 loads: 1 stores: 0
177746890:[LQ] execute_load instr_id: 51970992 vaddr: 0x7fa73bd1c5d8
177746891:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748008:[ROB] do_execution instr_id: 51970992 event_cycle: 2988892
177748484:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988912
177748485:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748486:[TRANSLATE] do_issue_translation instr_id: 51970992 paddr: 0x7fa73bd1c5d8 vaddr: 0x7fa73bd1c5d8 cycle: LOAD
177748511:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988913
177748512:[cpu0_DTLB] try_hit instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 12 way: 2 (HIT) type: LOAD cycle: 2988913
177748524:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988914
177748646:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988919
177748647:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988919
177748648:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD FULL
177748663:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988920
177748664:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988920
177748665:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177749082:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988953
177749083:[cpu0_L2C] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 1431 way: 2 (HIT) type: LOAD cycle: 2988953
177760641:[cpu0_ROB] entry:   0 instr_id: 51970992 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 2988892
177761101:[cpu0_LQ] entry: 107 instr_id: 51970992 address: 0x7fa73bd1c5d8 fetch_issued: true event_cycle: 2988892 waits on -
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "waits on -" ./debug_sp.txt
177755894:[cpu7_LQ] entry:   3 instr_id: 1438499 address: 0x7fa7dd173af0 fetch_issued: true event_cycle: 50864 waits on -
177755902:[cpu7_LQ] entry:  11 instr_id: 1438710 address: 0x7fa7dd173ac0 fetch_issued: true event_cycle: 50873 waits on -
177755904:[cpu7_LQ] entry:  13 instr_id: 1438356 address: 0x7fa7dd173af8 fetch_issued: true event_cycle: 50857 waits on -
177755906:[cpu7_LQ] entry:  15 instr_id: 1438353 address: 0x7fa7dd173ad0 fetch_issued: true event_cycle: 50856 waits on -
177755921:[cpu7_LQ] entry:  30 instr_id: 1437884 address: 0x7fa7dd173ac8 fetch_issued: true event_cycle: 50846 waits on -
177755922:[cpu7_LQ] entry:  31 instr_id: 1437885 address: 0x7fa7dd173ad0 fetch_issued: true event_cycle: 50846 waits on -
177755924:[cpu7_LQ] entry:  33 instr_id: 1437888 address: 0x7fa7dd173af0 fetch_issued: true event_cycle: 50847 waits on -
177755925:[cpu7_LQ] entry:  34 instr_id: 1438783 address: 0x7fa7dd173af8 fetch_issued: true event_cycle: 50876 waits on -
177755928:[cpu7_LQ] entry:  37 instr_id: 1438807 address: 0x7fa7dd173ad0 fetch_issued: true event_cycle: 50877 waits on -
177755934:[cpu7_LQ] entry:  43 instr_id: 1438298 address: 0x7fa7dd173ac0 fetch_issued: true event_cycle: 50853 waits on -
177755936:[cpu7_LQ] entry:  45 instr_id: 1438301 address: 0x7fa7dd173ae8 fetch_issued: true event_cycle: 50854 waits on -
177756633:[cpu2_LQ] entry:   1 instr_id: 7794718 address: 0x7fa5c94ef008 fetch_issued: true event_cycle: 314381 waits on -
177757366:[cpu3_LQ] entry:  32 instr_id: 4573832 address: 0x7fa7650fbd60 fetch_issued: true event_cycle: 178353 waits on -
177758169:[cpu6_LQ] entry: 101 instr_id: 1660282 address: 0x7fa7a3481c38 fetch_issued: true event_cycle: 58218 waits on -
177758863:[cpu4_LQ] entry:  86 instr_id: 19771865 address: 0x7fa512239570 fetch_issued: true event_cycle: 924004 waits on -
177759530:[cpu5_LQ] entry:  80 instr_id: 16496933 address: 0x7fa6fec482c0 fetch_issued: true event_cycle: 754614 waits on -
177760249:[cpu1_LQ] entry:  71 instr_id: 48363681 address: 0x7fa76521c080 fetch_issued: true event_cycle: 2751606 waits on -
177760253:[cpu1_LQ] entry:  75 instr_id: 48363788 address: 0x7fa76521c0a0 fetch_issued: true event_cycle: 2751612 waits on -
177761101:[cpu0_LQ] entry: 107 instr_id: 51970992 address: 0x7fa73bd1c5d8 fetch_issued: true event_cycle: 2988892 waits on -
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "51970992" ./debug_sp.txt
177746852:[DISPATCH] do_memory_scheduling instr_id: 51970992 loads: 1 stores: 0
177746890:[LQ] execute_load instr_id: 51970992 vaddr: 0x7fa73bd1c5d8
177746891:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748008:[ROB] do_execution instr_id: 51970992 event_cycle: 2988892
177748484:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988912
177748485:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748486:[TRANSLATE] do_issue_translation instr_id: 51970992 paddr: 0x7fa73bd1c5d8 vaddr: 0x7fa73bd1c5d8 cycle: LOAD
177748511:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988913
177748512:[cpu0_DTLB] try_hit instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 12 way: 2 (HIT) type: LOAD cycle: 2988913
177748524:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988914
177748646:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988919
177748647:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988919
177748648:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD FULL
177748663:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988920
177748664:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988920
177748665:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177749082:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988953
177749083:[cpu0_L2C] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 1431 way: 2 (HIT) type: LOAD cycle: 2988953
177760641:[cpu0_ROB] entry:   0 instr_id: 51970992 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 2988892
177761101:[cpu0_LQ] entry: 107 instr_id: 51970992 address: 0x7fa73bd1c5d8 fetch_issued: true event_cycle: 2988892 waits on -

mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "56075" ./debug_sp.txt
288509:[DISPATCH] do_memory_scheduling instr_id: 56075 loads: 1 stores: 0
288954:[LQ] execute_load instr_id: 56075 vaddr: 0x7ffdaf144020
288955:[channel] do_add_queue instr_id: 56075 address: 0x7ffdaf144020 v_address: 0x7ffdaf144020 type: LOAD
290324:[TAG] initiate_tag_check instr_id: 56075 address: 0x7ffdaf144020 v_address: 0x7ffdaf144020 type: LOAD response_requested: true event: 2520
290327:[channel] do_add_queue instr_id: 56075 address: 0x7ffdaf144020 v_address: 0x7ffdaf144020 type: LOAD
290328:[TRANSLATE] do_issue_translation instr_id: 56075 paddr: 0x7ffdaf144020 vaddr: 0x7ffdaf144020 cycle: LOAD
290456:[TAG] initiate_tag_check instr_id: 56075 address: 0x7ffdaf144020 v_address: 0x7ffdaf144020 type: LOAD response_requested: true event: 2521
290458:[cpu0_DTLB] try_hit instr_id: 56075 address: 0x7ffdaf144020 v_address: 0x7ffdaf144020 data: 0x0 set: 4 way: 1 (HIT) type: LOAD cycle: 2521
290477:[cpu0_L1D] try_hit instr_id: 56075 address: 0x5b140a7020 v_address: 0x7ffdaf144020 data: 0x0 set: 0 way: 0 (HIT) type: LOAD cycle: 2521
290586:[LSQ] finish instr_id: 56075 full_address: 0x7ffdaf144020 remain_mem_ops: 0 event_cycle: 0
292707:[ROB] do_execution instr_id: 56075 event_cycle: 2538
297193:[ROB] retire_rob instr_id: 56075 is retired
1426987:[DISPATCH] do_memory_scheduling instr_id: 256075 loads: 0 stores: 0
1440068:[ROB] do_execution instr_id: 256075 event_cycle: 11007
1441839:[ROB] retire_rob instr_id: 256075 is retired
2046956:[DISPATCH] do_memory_scheduling instr_id: 356075 loads: 0 stores: 0
2059051:[ROB] do_execution instr_id: 356075 event_cycle: 14642
2060693:[ROB] retire_rob instr_id: 356075 is retired
2660703:[DISPATCH] do_memory_scheduling instr_id: 456075 loads: 0 stores: 1
2660821:[LSQ] finish instr_id: 456075 full_address: 0x7fa50fa34250 remain_mem_ops: 0 event_cycle: 0
2673774:[ROB] do_execution instr_id: 456075 event_cycle: 18240
2676394:[ROB] retire_rob instr_id: 456075 is retired
2676404:[SQ] do_complete_store instr_id: 456075 vaddr: 7fa50fa34250
2676405:[channel] do_add_queue instr_id: 456075 address: 0x7fa50fa34250 v_address: 0x7fa50fa34250 type: WRITE
2676710:[TAG] initiate_tag_check instr_id: 456075 address: 0x7fa50fa34250 v_address: 0x7fa50fa34250 type: WRITE response_requested: false event: 18257
2676711:[channel] do_add_queue instr_id: 456075 address: 0x7fa50fa34250 v_address: 0x7fa50fa34250 type: LOAD
2676712:[TRANSLATE] do_issue_translation instr_id: 456075 paddr: 0x7fa50fa34250 vaddr: 0x7fa50fa34250 cycle: WRITE
2676893:[TAG] initiate_tag_check instr_id: 456075 address: 0x7fa50fa34250 v_address: 0x7fa50fa34250 type: LOAD response_requested: true event: 18258
2676894:[cpu6_DTLB] try_hit instr_id: 456075 address: 0x7fa50fa34250 v_address: 0x7fa50fa34250 data: 0x0 set: 4 way: 3 (HIT) type: LOAD cycle: 18258
2676975:[cpu6_L1D] try_hit instr_id: 456075 address: 0xc86778250 v_address: 0x7fa50fa34250 data: 0x0 set: 9 way: 9 (HIT) type: WRITE cycle: 18258
3297780:[DISPATCH] do_memory_scheduling instr_id: 560753 loads: 0 stores: 0
3297781:[DISPATCH] do_memory_scheduling instr_id: 560754 loads: 0 stores: 0
3297782:[DISPATCH] do_memory_scheduling instr_id: 560755 loads: 0 stores: 0
3297783:[DISPATCH] do_memory_scheduling instr_id: 560756 loads: 0 stores: 0
3310562:[ROB] do_execution instr_id: 560753 event_cycle: 21803
3310563:[ROB] do_execution instr_id: 560754 event_cycle: 21803
3310831:[ROB] do_execution instr_id: 560755 event_cycle: 21804
3310832:[ROB] do_execution instr_id: 560756 event_cycle: 21804
3314613:[ROB] retire_rob instr_id: 560753 is retired
3314614:[ROB] retire_rob instr_id: 560754 is retired
3314615:[ROB] retire_rob instr_id: 560755 is retired
3314616:[ROB] retire_rob instr_id: 560756 is retired
3889246:[DISPATCH] do_memory_scheduling instr_id: 656075 loads: 0 stores: 0
3902922:[ROB] do_execution instr_id: 656075 event_cycle: 24955
3908325:[ROB] retire_rob instr_id: 656075 is retired
4506197:[DISPATCH] do_memory_scheduling instr_id: 756075 loads: 0 stores: 0
4510466:[ROB] do_execution instr_id: 756075 event_cycle: 28411
4520825:[ROB] retire_rob instr_id: 756075 is retired
5167656:[DISPATCH] do_memory_scheduling instr_id: 856075 loads: 1 stores: 0
5168188:[LQ] execute_load instr_id: 856075 vaddr: 0x7fa5de860e78
5168189:[channel] do_add_queue instr_id: 856075 address: 0x7fa5de860e78 v_address: 0x7fa5de860e78 type: LOAD
5168492:[ROB] do_execution instr_id: 856075 event_cycle: 31972
5169395:[TAG] initiate_tag_check instr_id: 856075 address: 0x7fa5de860e78 v_address: 0x7fa5de860e78 type: LOAD response_requested: true event: 31976
5169398:[channel] do_add_queue instr_id: 856075 address: 0x7fa5de860e78 v_address: 0x7fa5de860e78 type: LOAD
5169399:[TRANSLATE] do_issue_translation instr_id: 856075 paddr: 0x7fa5de860e78 vaddr: 0x7fa5de860e78 cycle: LOAD
5169642:[TAG] initiate_tag_check instr_id: 856075 address: 0x7fa5de860e78 v_address: 0x7fa5de860e78 type: LOAD response_requested: true event: 31977
5169643:[cpu1_DTLB] try_hit instr_id: 856075 address: 0x7fa5de860e78 v_address: 0x7fa5de860e78 data: 0x0 set: 0 way: 2 (HIT) type: LOAD cycle: 31977
5169661:[cpu1_L1D] try_hit instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 data: 0x0 set: 57 way: 12 (MISS) type: LOAD cycle: 31977
5169662:[cpu1_L1D] handle_miss instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 type: LOAD local_prefetch: false cycle: 31977
5169663:[channel] do_add_queue instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 type: LOAD
5170020:[TAG] initiate_tag_check instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 type: LOAD response_requested: true event: 31979
5170021:[cpu1_L2C] try_hit instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 data: 0x0 set: 121 way: 16 (MISS) type: LOAD cycle: 31979
5170022:[cpu1_L2C] handle_miss instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 type: LOAD local_prefetch: false cycle: 31979
5170023:[channel] do_add_queue instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 type: LOAD
5187368:[TAG] initiate_tag_check instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 type: LOAD response_requested: true event: 16694
5187369:[LLC_0] try_hit instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 data: 0x0 set: 121 way: 1 (HIT) type: LOAD cycle: 16694
5187432:[cpu1_L2C_MSHR] finish_packet instr_id: 856075 address: 0x5478ee1e78 data: 0x0 type: LOAD to_finish: 2 event: 32053 current: 32053
5187646:[cpu1_L2C] handle_fill instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 set: 121 way: 0 type: LOAD prefetch_metadata: 0 cycle_enqueued: 31979 cycle: 32054
5187862:[cpu1_L1D_MSHR] finish_packet instr_id: 856075 address: 0x5478ee1e78 data: 0x0 type: LOAD to_finish: 1 event: 32055 current: 32055
5187864:[cpu1_L1D] handle_fill instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 set: 57 way: 3 type: LOAD prefetch_metadata: 0 cycle_enqueued: 31977 cycle: 32055
5187913:[LSQ] finish instr_id: 856075 full_address: 0x7fa5de860e78 remain_mem_ops: 0 event_cycle: 31972
5233123:[ROB] retire_rob instr_id: 856075 is retired
5744181:[DISPATCH] do_memory_scheduling instr_id: 956075 loads: 1 stores: 0
5744821:[LQ] execute_load instr_id: 956075 vaddr: 0x7fa74fd25e80
5744822:[channel] do_add_queue instr_id: 956075 address: 0x7fa74fd25e80 v_address: 0x7fa74fd25e80 type: LOAD
5746108:[LSQ] finish instr_id: 956075 full_address: 0x7fa74fd25e80 remain_mem_ops: 0 event_cycle: 0
5757218:[ROB] do_execution instr_id: 956075 event_cycle: 35077
5759068:[ROB] retire_rob instr_id: 956075 is retired
6366171:[DISPATCH] do_memory_scheduling instr_id: 1056075 loads: 0 stores: 0
6378054:[ROB] do_execution instr_id: 1056075 event_cycle: 38457
6380346:[ROB] retire_rob instr_id: 1056075 is retired
6991212:[DISPATCH] do_memory_scheduling instr_id: 1156075 loads: 0 stores: 0
7005053:[ROB] do_execution instr_id: 1156075 event_cycle: 41838
7007185:[ROB] retire_rob instr_id: 1156075 is retired
8874830:[DISPATCH] do_memory_scheduling instr_id: 1456075 loads: 1 stores: 0
8875428:[LQ] execute_load instr_id: 1456075 vaddr: 0x7fa5c949c990
8875429:[channel] do_add_queue instr_id: 1456075 address: 0x7fa5c949c990 v_address: 0x7fa5c949c990 type: LOAD
8876765:[TAG] initiate_tag_check instr_id: 1456075 address: 0x7fa5c949c990 v_address: 0x7fa5c949c990 type: LOAD response_requested: true event: 51545
8876767:[channel] do_add_queue instr_id: 1456075 address: 0x7fa5c949c990 v_address: 0x7fa5c949c990 type: LOAD
8876768:[TRANSLATE] do_issue_translation instr_id: 1456075 paddr: 0x7fa5c949c990 vaddr: 0x7fa5c949c990 cycle: LOAD
8876901:[TAG] initiate_tag_check instr_id: 1456075 address: 0x7fa5c949c990 v_address: 0x7fa5c949c990 type: LOAD response_requested: true event: 51546
8876903:[cpu0_DTLB] try_hit instr_id: 1456075 address: 0x7fa5c949c990 v_address: 0x7fa5c949c990 data: 0x0 set: 12 way: 0 (HIT) type: LOAD cycle: 51546
8876928:[cpu0_L1D] try_hit instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 data: 0x0 set: 38 way: 12 (MISS) type: LOAD cycle: 51546
8876929:[cpu0_L1D] handle_miss instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 type: LOAD local_prefetch: false cycle: 51546
8876930:[channel] do_add_queue instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 type: LOAD
8877086:[TAG] initiate_tag_check instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 type: LOAD response_requested: true event: 51547
8877087:[cpu0_L2C] try_hit instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 data: 0x0 set: 1510 way: 16 (MISS) type: LOAD cycle: 51547
8877088:[cpu0_L2C] handle_miss instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 type: LOAD local_prefetch: false cycle: 51547
8877089:[channel] do_add_queue instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 type: LOAD
8879002:[TAG] initiate_tag_check instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 type: LOAD response_requested: true event: 26853
8879003:[LLC_0] try_hit instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 data: 0x0 set: 486 way: 15 (MISS) type: LOAD cycle: 26853
8879004:[LLC_0] handle_miss instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 type: LOAD local_prefetch: false cycle: 26853
8879005:[channel] do_add_queue instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 type: LOAD
8879322:[LLC_0_MSHR] finish_packet instr_id: 1456075 address: 0x3f29537990 data: 0x0 type: LOAD to_finish: 1 event: 26854 current: 26854
8879323:[LLC_0] handle_fill instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 set: 486 way: 5 type: LOAD prefetch_metadata: 0 cycle_enqueued: 26853 cycle: 26854
8879454:[cpu0_L2C_MSHR] finish_packet instr_id: 1456075 address: 0x3f29537990 data: 0x0 type: LOAD to_finish: 1 event: 51560 current: 51560
8879455:[cpu0_L2C] handle_fill instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 set: 1510 way: 15 type: LOAD prefetch_metadata: 0 cycle_enqueued: 51547 cycle: 51560
8879543:[ROB] do_execution instr_id: 1456075 event_cycle: 51561
8879579:[cpu0_L1D_MSHR] finish_packet instr_id: 1456075 address: 0x3f29537990 data: 0x0 type: LOAD to_finish: 1 event: 51561 current: 51561
8879584:[cpu0_L1D] handle_fill instr_id: 1456075 address: 0x3f29537990 v_address: 0x7fa5c949c990 set: 38 way: 7 type: LOAD prefetch_metadata: 0 cycle_enqueued: 51546 cycle: 51561
8879738:[LSQ] finish instr_id: 1456075 full_address: 0x7fa5c949c990 remain_mem_ops: 0 event_cycle: 51561
8887059:[ROB] retire_rob instr_id: 1456075 is retired
9499595:[DISPATCH] do_memory_scheduling instr_id: 1560751 loads: 0 stores: 0
9499596:[DISPATCH] do_memory_scheduling instr_id: 1560752 loads: 1 stores: 0
9499597:[DISPATCH] do_memory_scheduling instr_id: 1560753 loads: 1 stores: 0
9499598:[DISPATCH] do_memory_scheduling instr_id: 1560754 loads: 0 stores: 0
9499599:[DISPATCH] do_memory_scheduling instr_id: 1560755 loads: 0 stores: 0
9499858:[LQ] execute_load instr_id: 1560752 vaddr: 0x7fa7dd17cc50
9499859:[channel] do_add_queue instr_id: 1560752 address: 0x7fa7dd17cc50 v_address: 0x7fa7dd17cc50 type: LOAD
9499860:[LQ] execute_load instr_id: 1560753 vaddr: 0x7fa7dd17cc58
9499861:[channel] do_add_queue instr_id: 1560753 address: 0x7fa7dd17cc58 v_address: 0x7fa7dd17cc58 type: LOAD
9500866:[DISPATCH] do_memory_scheduling instr_id: 1560758 loads: 1 stores: 0
9500867:[DISPATCH] do_memory_scheduling instr_id: 1560759 loads: 0 stores: 0
9501115:[LQ] execute_load instr_id: 1560758 vaddr: 0x7fa50fa34550
9501116:[channel] do_add_queue instr_id: 1560758 address: 0x7fa50fa34550 v_address: 0x7fa50fa34550 type: LOAD
9502047:[TAG] initiate_tag_check instr_id: 1560758 address: 0x7fa50fa34550 v_address: 0x7fa50fa34550 type: LOAD response_requested: true event: 54996
9502050:[channel] do_add_queue instr_id: 1560758 address: 0x7fa50fa34550 v_address: 0x7fa50fa34550 type: LOAD
9502051:[TRANSLATE] do_issue_translation instr_id: 1560758 paddr: 0x7fa50fa34550 vaddr: 0x7fa50fa34550 cycle: LOAD
9502112:[LSQ] finish instr_id: 1560752 full_address: 0x7fa7dd17cc50 remain_mem_ops: 0 event_cycle: 0
9502113:[LSQ] finish instr_id: 1560753 full_address: 0x7fa7dd17cc58 remain_mem_ops: 0 event_cycle: 0
9502201:[TAG] initiate_tag_check instr_id: 1560758 address: 0x7fa50fa34550 v_address: 0x7fa50fa34550 type: LOAD response_requested: true event: 54997
9502203:[cpu6_DTLB] try_hit instr_id: 1560758 address: 0x7fa50fa34550 v_address: 0x7fa50fa34550 data: 0x0 set: 4 way: 1 (HIT) type: LOAD cycle: 54997
9502427:[TAG] initiate_tag_check instr_id: 1560758 address: 0xc86778550 v_address: 0x7fa50fa34550 type: LOAD response_requested: true event: 54998
9502528:[cpu6_L1D] try_hit instr_id: 1560758 address: 0xc86778550 v_address: 0x7fa50fa34550 data: 0x0 set: 21 way: 11 (HIT) type: LOAD cycle: 54999
9502578:[LSQ] finish instr_id: 1560758 full_address: 0x7fa50fa34550 remain_mem_ops: 0 event_cycle: 0
9503448:[TAG] initiate_tag_check instr_id: 1560752 address: 0x7fa7dd17cc50 v_address: 0x7fa7dd17cc50 type: LOAD response_requested: true event: 55004
9503451:[channel] do_add_queue instr_id: 1560752 address: 0x7fa7dd17cc50 v_address: 0x7fa7dd17cc50 type: LOAD
9503452:[TRANSLATE] do_issue_translation instr_id: 1560752 paddr: 0x7fa7dd17cc50 vaddr: 0x7fa7dd17cc50 cycle: LOAD
9503580:[TAG] initiate_tag_check instr_id: 1560752 address: 0x7fa7dd17cc50 v_address: 0x7fa7dd17cc50 type: LOAD response_requested: true event: 55005
9503582:[cpu4_DTLB] try_hit instr_id: 1560752 address: 0x7fa7dd17cc50 v_address: 0x7fa7dd17cc50 data: 0x0 set: 12 way: 0 (HIT) type: LOAD cycle: 55005
9503678:[TAG] initiate_tag_check instr_id: 1560752 address: 0x537917dc50 v_address: 0x7fa7dd17cc50 type: LOAD response_requested: true event: 55006
9503680:[cpu4_L1D] try_hit instr_id: 1560752 address: 0x537917dc50 v_address: 0x7fa7dd17cc50 data: 0x0 set: 49 way: 4 (HIT) type: LOAD cycle: 55006
9506034:[ROB] do_execution instr_id: 1560751 event_cycle: 55019
9506035:[ROB] do_execution instr_id: 1560752 event_cycle: 55019
9506036:[ROB] do_execution instr_id: 1560753 event_cycle: 55019
9506229:[ROB] do_execution instr_id: 1560754 event_cycle: 55020
9506230:[ROB] do_execution instr_id: 1560755 event_cycle: 55020
9511427:[ROB] retire_rob instr_id: 1560751 is retired
9511428:[ROB] retire_rob instr_id: 1560752 is retired
9511429:[ROB] retire_rob instr_id: 1560753 is retired
9511680:[ROB] retire_rob instr_id: 1560754 is retired
9511681:[ROB] retire_rob instr_id: 1560755 is retired
9512644:[ROB] do_execution instr_id: 1560758 event_cycle: 55059
9512645:[ROB] do_execution instr_id: 1560759 event_cycle: 55059
9515459:[ROB] retire_rob instr_id: 1560758 is retired
9515460:[ROB] retire_rob instr_id: 1560759 is retired
9701968:[TAG] initiate_tag_check instr_id: 1593879 address: 0x7e008e4b8 v_address: 0x7fa62f2b94b8 type: LOAD response_requested: true event: 56075
9701969:[cpu5_L2C] try_hit instr_id: 1593879 address: 0x7e008e4b8 v_address: 0x7fa62f2b94b8 data: 0x0 set: 914 way: 16 (MISS) type: LOAD cycle: 56075
9701970:[cpu5_L2C] handle_miss instr_id: 1593879 address: 0x7e008e4b8 v_address: 0x7fa62f2b94b8 type: LOAD local_prefetch: false cycle: 56075
9701972:[cpu5_L1D_MSHR] finish_packet instr_id: 1593841 address: 0xc635a28e0 data: 0x0 type: LOAD to_finish: 1 event: 56075 current: 56075
9701973:[cpu5_L1D] handle_fill instr_id: 1593841 address: 0xc635a28e0 v_address: 0x7fa7650f18e0 set: 35 way: 8 type: LOAD prefetch_metadata: 0 cycle_enqueued: 56072 cycle: 56075
9701974:[TAG] initiate_tag_check instr_id: 1593944 address: 0x7fa511237550 v_address: 0x7fa511237550 type: LOAD response_requested: true event: 56075
9701975:[TAG] initiate_tag_check instr_id: 1593945 address: 0x7fa7650ed908 v_address: 0x7fa7650ed908 type: LOAD response_requested: true event: 56075
9701980:[TAG] initiate_tag_check instr_id: 1593880 address: 0x7fa6f23a9a98 v_address: 0x7fa6f23a9a98 type: LOAD response_requested: true event: 56075
9701981:[TAG] initiate_tag_check instr_id: 1593907 address: 0x7fa62f2b94c0 v_address: 0x7fa62f2b94c0 type: LOAD response_requested: true event: 56075
9701982:[cpu5_DTLB] try_hit instr_id: 1593880 address: 0x7fa6f23a9a98 v_address: 0x7fa6f23a9a98 data: 0x0 set: 9 way: 4 (MISS) type: LOAD cycle: 56075
9701983:[cpu5_DTLB] handle_miss instr_id: 1593880 address: 0x7fa6f23a9a98 v_address: 0x7fa6f23a9a98 type: LOAD local_prefetch: false cycle: 56075
9701985:[cpu5_DTLB] try_hit instr_id: 1593907 address: 0x7fa62f2b94c0 v_address: 0x7fa62f2b94c0 data: 0x0 set: 9 way: 2 (HIT) type: LOAD cycle: 56075
9701986:[TAG] initiate_tag_check instr_id: 1592746 address: 0x596ba8f468 v_address: 0x7fa706eff468 type: LOAD response_requested: true event: 56075
9701987:[cpu6_L2C] try_hit instr_id: 1592746 address: 0x596ba8f468 v_address: 0x7fa706eff468 data: 0x0 set: 977 way: 16 (MISS) type: LOAD cycle: 56075
9701988:[cpu6_L2C] handle_miss instr_id: 1592746 address: 0x596ba8f468 v_address: 0x7fa706eff468 type: LOAD local_prefetch: false cycle: 56075
9701994:[ROB] do_execution instr_id: 1591668 event_cycle: 56075
9701995:[ROB] do_execution instr_id: 1591669 event_cycle: 56075
9701996:[ROB] do_execution instr_id: 1591670 event_cycle: 56075
9701997:[ROB] do_execution instr_id: 1591671 event_cycle: 56075
9702011:[ROB] do_execution instr_id: 1593214 event_cycle: 56075
9702012:[ROB] do_execution instr_id: 1593240 event_cycle: 56075
9702013:[ROB] do_execution instr_id: 1593241 event_cycle: 56075
9702014:[ROB] do_execution instr_id: 1593242 event_cycle: 56075
9702027:[TAG] initiate_tag_check instr_id: 1592962 address: 0x5ca577d0c0 v_address: 0x7fa74fd2a0c0 type: LOAD response_requested: true event: 56075
9702028:[cpu2_L2C] try_hit instr_id: 1592962 address: 0x5ca577d0c0 v_address: 0x7fa74fd2a0c0 data: 0x0 set: 1859 way: 16 (MISS) type: LOAD cycle: 56075
9702029:[cpu2_L2C] handle_miss instr_id: 1592962 address: 0x5ca577d0c0 v_address: 0x7fa74fd2a0c0 type: LOAD local_prefetch: false cycle: 56075
9702031:[cpu2_L1D_MSHR] finish_packet instr_id: 1591021 address: 0x2cab764ac8 data: 0x0 type: WRITE to_finish: 2 event: 56075 current: 56075
9702032:[cpu2_L1D_MSHR] finish_packet instr_id: 1592960 address: 0x24c0a09358 data: 0x0 type: LOAD to_finish: 2 event: 56075 current: 56075
9702033:[cpu2_L1D_TRANSLATE] finish_translation p_page: 0x75d6c0, paddr: 0x2148d6e260 vaddr: 0x7fa512239260 cycle: 56075
9702034:[cpu2_L1D_TRANSLATE] finish_translation p_page: 0x75d6c0, paddr: 0x2148d6e540 vaddr: 0x7fa512239540 cycle: 56075
9702035:[cpu2_L1D] handle_fill instr_id: 1591021 address: 0x2cab764ac8 v_address: 0x7fa6568eaac8 set: 43 way: 9 type: WRITE prefetch_metadata: 0 cycle_enqueued: 56063 cycle: 56075
9702036:[cpu2_L1D] handle_fill instr_id: 1592960 address: 0x24c0a09358 v_address: 0x7fa751a80358 set: 13 way: 9 type: LOAD prefetch_metadata: 0 cycle_enqueued: 56071 cycle: 56075
9702037:[TAG] initiate_tag_check instr_id: 1591395 address: 0x2148d6e260 v_address: 0x7fa512239260 type: WRITE response_requested: false event: 56075
9702038:[TAG] initiate_tag_check instr_id: 1593027 address: 0x7fa751a80320 v_address: 0x7fa751a80320 type: LOAD response_requested: true event: 56075
9702041:[cpu2_L1D] try_hit instr_id: 1593057 address: 0x2148d6e540 v_address: 0x7fa512239540 data: 0x0 set: 21 way: 5 (HIT) type: LOAD cycle: 56075
9702042:[cpu2_L1D] try_hit instr_id: 1591395 address: 0x2148d6e260 v_address: 0x7fa512239260 data: 0x0 set: 9 way: 3 (HIT) type: WRITE cycle: 56075
9702043:[TAG] initiate_tag_check instr_id: 1594090 address: 0x7fa5c949ba90 v_address: 0x7fa5c949ba90 type: LOAD response_requested: true event: 56075
9702044:[cpu0_DTLB] try_hit instr_id: 1594090 address: 0x7fa5c949ba90 v_address: 0x7fa5c949ba90 data: 0x0 set: 11 way: 1 (HIT) type: LOAD cycle: 56075
9702045:[cpu6_DTLB_MSHR] finish_packet instr_id: 1592775 address: 0x7fa7650ff0b8 data: 0x16f7040 type: LOAD to_finish: 1 event: 56075 current: 56075
9702046:[cpu6_DTLB] handle_fill instr_id: 1592775 address: 0x7fa7650ff0b8 v_address: 0x7fa7650ff0b8 set: 15 way: 0 type: LOAD prefetch_metadata: 0 cycle_enqueued: 56073 cycle: 56075
9702052:[ROB] do_execution instr_id: 1593877 event_cycle: 56075
9702053:[ROB] do_execution instr_id: 1593878 event_cycle: 56075
9702054:[ROB] do_execution instr_id: 1593879 event_cycle: 56075
9702055:[ROB] do_execution instr_id: 1593880 event_cycle: 56075
9702064:[TAG] initiate_tag_check instr_id: 1594010 address: 0x3f29535e40 v_address: 0x0 type: WRITE response_requested: false event: 56075
9702065:[cpu4_L2C] try_hit instr_id: 1594010 address: 0x3f29535e40 v_address: 0x0 data: 0x0 set: 1401 way: 11 (HIT) type: WRITE cycle: 56075
9702066:[cpu1_L1D_MSHR] finish_packet instr_id: 0 address: 0x1ac52b8 data: 0x0 type: TRANSLATION to_finish: 1 event: 56075 current: 56075
9702067:[cpu1_L1D] handle_fill instr_id: 0 address: 0x1ac52b8 v_address: 0x7fa77a8570d0 set: 10 way: 7 type: TRANSLATION prefetch_metadata: 0 cycle_enqueued: 55924 cycle: 56075
9702070:[cpu0_L1D_TRANSLATE] finish_translation p_page: 0x1886000, paddr: 0x3f29536a90 vaddr: 0x7fa5c949ba90 cycle: 56075
9702071:[TAG] initiate_tag_check instr_id: 1594091 address: 0x7fa74fd2ba88 v_address: 0x7fa74fd2ba88 type: LOAD response_requested: true event: 56075
9702072:[TAG] initiate_tag_check instr_id: 1594147 address: 0x55cd3e7a8490 v_address: 0x55cd3e7a8490 type: LOAD response_requested: true event: 56075
9702077:[cpu0_L1D] try_hit instr_id: 1594090 address: 0x3f29536a90 v_address: 0x7fa5c949ba90 data: 0x0 set: 42 way: 11 (HIT) type: LOAD cycle: 56075
9702078:[TAG] initiate_tag_check instr_id: 1592990 address: 0x7fa6fec3ad70 v_address: 0x7fa6fec3ad70 type: LOAD response_requested: true event: 56075
9702079:[cpu2_STLB] try_hit instr_id: 1592990 address: 0x7fa6fec3ad70 v_address: 0x7fa6fec3ad70 data: 0x0 set: 58 way: 4 (HIT) type: LOAD cycle: 56075
9702080:[cpu2_DTLB_MSHR] finish_packet instr_id: 1592990 address: 0x7fa6fec3ad70 data: 0x1764008 type: LOAD to_finish: 1 event: 56075 current: 56075
9702081:[cpu2_DTLB] handle_fill instr_id: 1592990 address: 0x7fa6fec3ad70 v_address: 0x7fa6fec3ad70 set: 10 way: 2 type: LOAD prefetch_metadata: 0 cycle_enqueued: 56074 cycle: 56075
9702082:[TAG] initiate_tag_check instr_id: 1592992 address: 0x7fa6fec393e0 v_address: 0x7fa6fec393e0 type: LOAD response_requested: true event: 56075
9702083:[TAG] initiate_tag_check instr_id: 1593027 address: 0x7fa751a80320 v_address: 0x7fa751a80320 type: LOAD response_requested: true event: 56075
9702084:[cpu2_DTLB] try_hit instr_id: 1592992 address: 0x7fa6fec393e0 v_address: 0x7fa6fec393e0 data: 0x0 set: 9 way: 4 (MISS) type: LOAD cycle: 56075
9702085:[cpu2_DTLB] handle_miss instr_id: 1592992 address: 0x7fa6fec393e0 v_address: 0x7fa6fec393e0 type: LOAD local_prefetch: false cycle: 56075
9702087:[cpu2_DTLB] try_hit instr_id: 1593027 address: 0x7fa751a80320 v_address: 0x7fa751a80320 data: 0x0 set: 0 way: 3 (HIT) type: LOAD cycle: 56075
9702088:[cpu6_L1D_TRANSLATE] finish_translation p_page: 0x16f7040, paddr: 0x2e005e20b8 vaddr: 0x7fa7650ff0b8 cycle: 56075
9702089:[TAG] initiate_tag_check instr_id: 1592775 address: 0x2e005e20b8 v_address: 0x7fa7650ff0b8 type: LOAD response_requested: true event: 56075
9702090:[TAG] initiate_tag_check instr_id: 1591966 address: 0x7fa61cbebe10 v_address: 0x7fa61cbebe10 type: WRITE response_requested: false event: 56075
9702093:[cpu6_L1D] try_hit instr_id: 1592775 address: 0x2e005e20b8 v_address: 0x7fa7650ff0b8 data: 0x0 set: 2 way: 12 (MISS) type: LOAD cycle: 56075
9702094:[cpu6_L1D] handle_miss instr_id: 1592775 address: 0x2e005e20b8 v_address: 0x7fa7650ff0b8 type: LOAD local_prefetch: false cycle: 56075
9702100:[ROB] do_execution instr_id: 1591714 event_cycle: 56075
9702101:[ROB] do_execution instr_id: 1591715 event_cycle: 56075
9702102:[ROB] do_execution instr_id: 1591745 event_cycle: 56075
9702103:[ROB] do_execution instr_id: 1591746 event_cycle: 56075
9702115:[TAG] initiate_tag_check instr_id: 1591431 address: 0x7fa6069e3890 v_address: 0x7fa6069e3890 type: WRITE response_requested: false event: 56075
9702116:[TAG] initiate_tag_check instr_id: 1594125 address: 0x7fa78d26ba18 v_address: 0x7fa78d26ba18 type: LOAD response_requested: true event: 56075
9702121:[TAG] initiate_tag_check instr_id: 1593880 address: 0x7fa6f23a9a98 v_address: 0x7fa6f23a9a98 type: LOAD response_requested: true event: 56075
9702122:[cpu5_STLB] try_hit instr_id: 1593880 address: 0x7fa6f23a9a98 v_address: 0x7fa6f23a9a98 data: 0x0 set: 41 way: 0 (HIT) type: LOAD cycle: 56075
9702127:[ROB] do_execution instr_id: 1591818 event_cycle: 56075
9702128:[ROB] do_execution instr_id: 1591840 event_cycle: 56075
9702129:[ROB] do_execution instr_id: 1591841 event_cycle: 56075
9702130:[ROB] do_execution instr_id: 1591842 event_cycle: 56075
9702250:[cpu5_DTLB] handle_fill instr_id: 1593880 address: 0x7fa6f23a9a98 v_address: 0x7fa6f23a9a98 set: 9 way: 3 type: LOAD prefetch_metadata: 0 cycle_enqueued: 56075 cycle: 56076
9702363:[cpu2_DTLB] handle_fill instr_id: 1592992 address: 0x7fa6fec393e0 v_address: 0x7fa6fec393e0 set: 9 way: 2 type: LOAD prefetch_metadata: 0 cycle_enqueued: 56075 cycle: 56077
9702581:[cpu6_L2C] handle_fill instr_id: 1592746 address: 0x596ba8f468 v_address: 0x7fa706eff468 set: 977 way: 12 type: LOAD prefetch_metadata: 0 cycle_enqueued: 56075 cycle: 56078
9702724:[cpu2_L2C] handle_fill instr_id: 1592962 address: 0x5ca577d0c0 v_address: 0x7fa74fd2a0c0 set: 1859 way: 11 type: LOAD prefetch_metadata: 0 cycle_enqueued: 56075 cycle: 56078
9703336:[cpu6_L1D] handle_fill instr_id: 1592775 address: 0x2e005e20b8 v_address: 0x7fa7650ff0b8 set: 2 way: 3 type: LOAD prefetch_metadata: 0 cycle_enqueued: 56075 cycle: 56082
9706916:[LSQ] finish instr_id: 1593241 full_address: 0x7fa7dd179c88 remain_mem_ops: 0 event_cycle: 56075
9720435:[cpu5_L2C] handle_fill instr_id: 1593879 address: 0x7e008e4b8 v_address: 0x7fa62f2b94b8 set: 914 way: 2 type: LOAD prefetch_metadata: 0 cycle_enqueued: 56075 cycle: 56166
9720640:[LSQ] finish instr_id: 1593879 full_address: 0x7fa62f2b94b8 remain_mem_ops: 0 event_cycle: 56075
9721636:[LSQ] finish instr_id: 1593880 full_address: 0x7fa6f23a9a98 remain_mem_ops: 0 event_cycle: 56075
^C
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "56075" ./debug_sp.txt
288509:[DISPATCH] do_memory_scheduling instr_id: 56075 loads: 1 stores: 0
288954:[LQ] execute_load instr_id: 56075 vaddr: 0x7ffdaf144020
288955:[channel] do_add_queue instr_id: 56075 address: 0x7ffdaf144020 v_address: 0x7ffdaf144020 type: LOAD
290324:[TAG] initiate_tag_check instr_id: 56075 address: 0x7ffdaf144020 v_address: 0x7ffdaf144020 type: LOAD response_requested: true event: 2520
290327:[channel] do_add_queue instr_id: 56075 address: 0x7ffdaf144020 v_address: 0x7ffdaf144020 type: LOAD
290328:[TRANSLATE] do_issue_translation instr_id: 56075 paddr: 0x7ffdaf144020 vaddr: 0x7ffdaf144020 cycle: LOAD
290456:[TAG] initiate_tag_check instr_id: 56075 address: 0x7ffdaf144020 v_address: 0x7ffdaf144020 type: LOAD response_requested: true event: 2521
290458:[cpu0_DTLB] try_hit instr_id: 56075 address: 0x7ffdaf144020 v_address: 0x7ffdaf144020 data: 0x0 set: 4 way: 1 (HIT) type: LOAD cycle: 2521
290477:[cpu0_L1D] try_hit instr_id: 56075 address: 0x5b140a7020 v_address: 0x7ffdaf144020 data: 0x0 set: 0 way: 0 (HIT) type: LOAD cycle: 2521
290586:[LSQ] finish instr_id: 56075 full_address: 0x7ffdaf144020 remain_mem_ops: 0 event_cycle: 0
292707:[ROB] do_execution instr_id: 56075 event_cycle: 2538
297193:[ROB] retire_rob instr_id: 56075 is retired
1426987:[DISPATCH] do_memory_scheduling instr_id: 256075 loads: 0 stores: 0
1440068:[ROB] do_execution instr_id: 256075 event_cycle: 11007
1441839:[ROB] retire_rob instr_id: 256075 is retired
2046956:[DISPATCH] do_memory_scheduling instr_id: 356075 loads: 0 stores: 0
2059051:[ROB] do_execution instr_id: 356075 event_cycle: 14642
2060693:[ROB] retire_rob instr_id: 356075 is retired
2660703:[DISPATCH] do_memory_scheduling instr_id: 456075 loads: 0 stores: 1
2660821:[LSQ] finish instr_id: 456075 full_address: 0x7fa50fa34250 remain_mem_ops: 0 event_cycle: 0
2673774:[ROB] do_execution instr_id: 456075 event_cycle: 18240
2676394:[ROB] retire_rob instr_id: 456075 is retired
2676404:[SQ] do_complete_store instr_id: 456075 vaddr: 7fa50fa34250
2676405:[channel] do_add_queue instr_id: 456075 address: 0x7fa50fa34250 v_address: 0x7fa50fa34250 type: WRITE
2676710:[TAG] initiate_tag_check instr_id: 456075 address: 0x7fa50fa34250 v_address: 0x7fa50fa34250 type: WRITE response_requested: false event: 18257
2676711:[channel] do_add_queue instr_id: 456075 address: 0x7fa50fa34250 v_address: 0x7fa50fa34250 type: LOAD
2676712:[TRANSLATE] do_issue_translation instr_id: 456075 paddr: 0x7fa50fa34250 vaddr: 0x7fa50fa34250 cycle: WRITE
2676893:[TAG] initiate_tag_check instr_id: 456075 address: 0x7fa50fa34250 v_address: 0x7fa50fa34250 type: LOAD response_requested: true event: 18258
2676894:[cpu6_DTLB] try_hit instr_id: 456075 address: 0x7fa50fa34250 v_address: 0x7fa50fa34250 data: 0x0 set: 4 way: 3 (HIT) type: LOAD cycle: 18258
2676975:[cpu6_L1D] try_hit instr_id: 456075 address: 0xc86778250 v_address: 0x7fa50fa34250 data: 0x0 set: 9 way: 9 (HIT) type: WRITE cycle: 18258
3297780:[DISPATCH] do_memory_scheduling instr_id: 560753 loads: 0 stores: 0
3297781:[DISPATCH] do_memory_scheduling instr_id: 560754 loads: 0 stores: 0
3297782:[DISPATCH] do_memory_scheduling instr_id: 560755 loads: 0 stores: 0
3297783:[DISPATCH] do_memory_scheduling instr_id: 560756 loads: 0 stores: 0
3310562:[ROB] do_execution instr_id: 560753 event_cycle: 21803
3310563:[ROB] do_execution instr_id: 560754 event_cycle: 21803
3310831:[ROB] do_execution instr_id: 560755 event_cycle: 21804
3310832:[ROB] do_execution instr_id: 560756 event_cycle: 21804
3314613:[ROB] retire_rob instr_id: 560753 is retired
3314614:[ROB] retire_rob instr_id: 560754 is retired
3314615:[ROB] retire_rob instr_id: 560755 is retired
3314616:[ROB] retire_rob instr_id: 560756 is retired
3889246:[DISPATCH] do_memory_scheduling instr_id: 656075 loads: 0 stores: 0
3902922:[ROB] do_execution instr_id: 656075 event_cycle: 24955
3908325:[ROB] retire_rob instr_id: 656075 is retired
4506197:[DISPATCH] do_memory_scheduling instr_id: 756075 loads: 0 stores: 0
4510466:[ROB] do_execution instr_id: 756075 event_cycle: 28411
4520825:[ROB] retire_rob instr_id: 756075 is retired
5167656:[DISPATCH] do_memory_scheduling instr_id: 856075 loads: 1 stores: 0
5168188:[LQ] execute_load instr_id: 856075 vaddr: 0x7fa5de860e78
5168189:[channel] do_add_queue instr_id: 856075 address: 0x7fa5de860e78 v_address: 0x7fa5de860e78 type: LOAD
5168492:[ROB] do_execution instr_id: 856075 event_cycle: 31972
5169395:[TAG] initiate_tag_check instr_id: 856075 address: 0x7fa5de860e78 v_address: 0x7fa5de860e78 type: LOAD response_requested: true event: 31976
5169398:[channel] do_add_queue instr_id: 856075 address: 0x7fa5de860e78 v_address: 0x7fa5de860e78 type: LOAD
5169399:[TRANSLATE] do_issue_translation instr_id: 856075 paddr: 0x7fa5de860e78 vaddr: 0x7fa5de860e78 cycle: LOAD
5169642:[TAG] initiate_tag_check instr_id: 856075 address: 0x7fa5de860e78 v_address: 0x7fa5de860e78 type: LOAD response_requested: true event: 31977
5169643:[cpu1_DTLB] try_hit instr_id: 856075 address: 0x7fa5de860e78 v_address: 0x7fa5de860e78 data: 0x0 set: 0 way: 2 (HIT) type: LOAD cycle: 31977
5169661:[cpu1_L1D] try_hit instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 data: 0x0 set: 57 way: 12 (MISS) type: LOAD cycle: 31977
5169662:[cpu1_L1D] handle_miss instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 type: LOAD local_prefetch: false cycle: 31977
5169663:[channel] do_add_queue instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 type: LOAD
5170020:[TAG] initiate_tag_check instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 type: LOAD response_requested: true event: 31979
5170021:[cpu1_L2C] try_hit instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 data: 0x0 set: 121 way: 16 (MISS) type: LOAD cycle: 31979
5170022:[cpu1_L2C] handle_miss instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 type: LOAD local_prefetch: false cycle: 31979
5170023:[channel] do_add_queue instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 type: LOAD
5187368:[TAG] initiate_tag_check instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 type: LOAD response_requested: true event: 16694
5187369:[LLC_0] try_hit instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 data: 0x0 set: 121 way: 1 (HIT) type: LOAD cycle: 16694
5187432:[cpu1_L2C_MSHR] finish_packet instr_id: 856075 address: 0x5478ee1e78 data: 0x0 type: LOAD to_finish: 2 event: 32053 current: 32053
5187646:[cpu1_L2C] handle_fill instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 set: 121 way: 0 type: LOAD prefetch_metadata: 0 cycle_enqueued: 31979 cycle: 32054
5187862:[cpu1_L1D_MSHR] finish_packet instr_id: 856075 address: 0x5478ee1e78 data: 0x0 type: LOAD to_finish: 1 event: 32055 current: 32055
5187864:[cpu1_L1D] handle_fill instr_id: 856075 address: 0x5478ee1e78 v_address: 0x7fa5de860e78 set: 57 way: 3 type: LOAD prefetch_metadata: 0 cycle_enqueued: 31977 cycle: 32055
5187913:[LSQ] finish instr_id: 856075 full_address: 0x7fa5de860e78 remain_mem_ops: 0 event_cycle: 31972
5233123:[ROB] retire_rob instr_id: 856075 is retired
5744181:[DISPATCH] do_memory_scheduling instr_id: 956075 loads: 1 stores: 0
5744821:[LQ] execute_load instr_id: 956075 vaddr: 0x7fa74fd25e80
5744822:[channel] do_add_queue instr_id: 956075 address: 0x7fa74fd25e80 v_address: 0x7fa74fd25e80 type: LOAD
5746108:[LSQ] finish instr_id: 956075 full_address: 0x7fa74fd25e80 remain_mem_ops: 0 event_cycle: 0
5757218:[ROB] do_execution instr_id: 956075 event_cycle: 35077
5759068:[ROB] retire_rob instr_id: 956075 is retired
6366171:[DISPATCH] do_memory_scheduling instr_id: 1056075 loads: 0 stores: 0
6378054:[ROB] do_execution instr_id: 1056075 event_cycle: 38457
6380346:[ROB] retire_rob instr_id: 1056075 is retired
6991212:[DISPATCH] do_memory_scheduling instr_id: 1156075 loads: 0 stores: 0
7005053:[ROB] do_execution instr_id: 1156075 event_cycle: 41838
7007185:[ROB] retire_rob instr_id: 1156075 is retired
^C
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "51970992" ./debug_sp.txt
177746852:[DISPATCH] do_memory_scheduling instr_id: 51970992 loads: 1 stores: 0
177746890:[LQ] execute_load instr_id: 51970992 vaddr: 0x7fa73bd1c5d8
177746891:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748008:[ROB] do_execution instr_id: 51970992 event_cycle: 2988892
177748484:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988912
177748485:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748486:[TRANSLATE] do_issue_translation instr_id: 51970992 paddr: 0x7fa73bd1c5d8 vaddr: 0x7fa73bd1c5d8 cycle: LOAD
177748511:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988913
177748512:[cpu0_DTLB] try_hit instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 12 way: 2 (HIT) type: LOAD cycle: 2988913
177748524:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988914
177748646:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988919
177748647:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988919
177748648:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD FULL
177748663:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988920
177748664:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988920
177748665:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177749082:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988953
177749083:[cpu0_L2C] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 1431 way: 2 (HIT) type: LOAD cycle: 2988953
177760641:[cpu0_ROB] entry:   0 instr_id: 51970992 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 2988892
177761101:[cpu0_LQ] entry: 107 instr_id: 51970992 address: 0x7fa73bd1c5d8 fetch_issued: true event_cycle: 2988892 waits on -

mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "51970992" ./debug_sp.txt
177746852:[DISPATCH] do_memory_scheduling instr_id: 51970992 loads: 1 stores: 0
177746890:[LQ] execute_load instr_id: 51970992 vaddr: 0x7fa73bd1c5d8
177746891:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748008:[ROB] do_execution instr_id: 51970992 event_cycle: 2988892
177748484:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988912
177748485:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748486:[TRANSLATE] do_issue_translation instr_id: 51970992 paddr: 0x7fa73bd1c5d8 vaddr: 0x7fa73bd1c5d8 cycle: LOAD
177748511:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988913
177748512:[cpu0_DTLB] try_hit instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 12 way: 2 (HIT) type: LOAD cycle: 2988913
177748524:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988914
177748646:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988919
177748647:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988919
177748648:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD FULL
177748663:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988920
177748664:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988920
177748665:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177749082:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988953
177749083:[cpu0_L2C] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 1431 way: 2 (HIT) type: LOAD cycle: 2988953
177760641:[cpu0_ROB] entry:   0 instr_id: 51970992 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 2988892
177761101:[cpu0_LQ] entry: 107 instr_id: 51970992 address: 0x7fa73bd1c5d8 fetch_issued: true event_cycle: 2988892 waits on -

mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "359089" ./debug_sp.txt
2066234:[DISPATCH] do_memory_scheduling instr_id: 359089 loads: 1 stores: 0
2066476:[LQ] execute_load instr_id: 359089 vaddr: 0x7fa7b5b40810
2066477:[channel] do_add_queue instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
2067343:[TAG] initiate_tag_check instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 14690
2067345:[channel] do_add_queue instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
2067346:[TRANSLATE] do_issue_translation instr_id: 359089 paddr: 0x7fa7b5b40810 vaddr: 0x7fa7b5b40810 cycle: LOAD
2067508:[TAG] initiate_tag_check instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 14691
2067510:[cpu6_DTLB] try_hit instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 data: 0x0 set: 0 way: 3 (HIT) type: LOAD cycle: 14691
2067538:[cpu6_L1D] try_hit instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 data: 0x0 set: 32 way: 12 (MISS) type: LOAD cycle: 14691
2067539:[cpu6_L1D] handle_miss instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD local_prefetch: false cycle: 14691
2067540:[channel] do_add_queue instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD
2068871:[TAG] initiate_tag_check instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 14699
2068872:[cpu6_L2C] try_hit instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 data: 0x0 set: 160 way: 0 (HIT) type: LOAD cycle: 14699
2068873:[cpu6_L1D_MSHR] finish_packet instr_id: 359089 address: 0x541afe2810 data: 0x0 type: LOAD to_finish: 1 event: 14699 current: 14699
2068875:[cpu6_L1D] handle_fill instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 set: 32 way: 10 type: LOAD prefetch_metadata: 0 cycle_enqueued: 14691 cycle: 14699
2068877:[channel] do_add_queue instr_id: 359089 address: 0x2e4c715820 v_address: 0x0 type: WRITE
2069002:[LSQ] finish instr_id: 359089 full_address: 0x7fa7b5b40810 remain_mem_ops: 0 event_cycle: 0
2069045:[TAG] initiate_tag_check instr_id: 359089 address: 0x2e4c715820 v_address: 0x0 type: WRITE response_requested: false event: 14700
2069046:[cpu6_L2C] try_hit instr_id: 359089 address: 0x2e4c715820 v_address: 0x0 data: 0x0 set: 1376 way: 2 (HIT) type: WRITE cycle: 14700
2078772:[ROB] do_execution instr_id: 359089 event_cycle: 14757
2081403:[ROB] retire_rob instr_id: 359089 is retired
8261143:[DISPATCH] do_memory_scheduling instr_id: 1359089 loads: 1 stores: 0
8261396:[LQ] execute_load instr_id: 1359089 vaddr: 0x7ffdaf144150
8261397:[channel] do_add_queue instr_id: 1359089 address: 0x7ffdaf144150 v_address: 0x7ffdaf144150 type: LOAD
8264617:[LSQ] finish instr_id: 1359089 full_address: 0x7ffdaf144150 remain_mem_ops: 0 event_cycle: 0
8277540:[ROB] do_execution instr_id: 1359089 event_cycle: 48310
8279731:[ROB] retire_rob instr_id: 1359089 is retired
^C

//정상로그
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "359089" ./debug_sp.txt
2066234:[DISPATCH] do_memory_scheduling instr_id: 359089 loads: 1 stores: 0
2066476:[LQ] execute_load instr_id: 359089 vaddr: 0x7fa7b5b40810
2066477:[channel] do_add_queue instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
2067343:[TAG] initiate_tag_check instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 14690
2067345:[channel] do_add_queue instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
2067346:[TRANSLATE] do_issue_translation instr_id: 359089 paddr: 0x7fa7b5b40810 vaddr: 0x7fa7b5b40810 cycle: LOAD
2067508:[TAG] initiate_tag_check instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 14691
2067510:[cpu6_DTLB] try_hit instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 data: 0x0 set: 0 way: 3 (HIT) type: LOAD cycle: 14691
2067538:[cpu6_L1D] try_hit instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 data: 0x0 set: 32 way: 12 (MISS) type: LOAD cycle: 14691
2067539:[cpu6_L1D] handle_miss instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD local_prefetch: false cycle: 14691
2067540:[channel] do_add_queue instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD
2068871:[TAG] initiate_tag_check instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 14699
2068872:[cpu6_L2C] try_hit instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 data: 0x0 set: 160 way: 0 (HIT) type: LOAD cycle: 14699
2068873:[cpu6_L1D_MSHR] finish_packet instr_id: 359089 address: 0x541afe2810 data: 0x0 type: LOAD to_finish: 1 event: 14699 current: 14699
2068875:[cpu6_L1D] handle_fill instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 set: 32 way: 10 type: LOAD prefetch_metadata: 0 cycle_enqueued: 14691 cycle: 14699
2068877:[channel] do_add_queue instr_id: 359089 address: 0x2e4c715820 v_address: 0x0 type: WRITE
2069002:[LSQ] finish instr_id: 359089 full_address: 0x7fa7b5b40810 remain_mem_ops: 0 event_cycle: 0
2069045:[TAG] initiate_tag_check instr_id: 359089 address: 0x2e4c715820 v_address: 0x0 type: WRITE response_requested: false event: 14700
2069046:[cpu6_L2C] try_hit instr_id: 359089 address: 0x2e4c715820 v_address: 0x0 data: 0x0 set: 1376 way: 2 (HIT) type: WRITE cycle: 14700
2078772:[ROB] do_execution instr_id: 359089 event_cycle: 14757
2081403:[ROB] retire_rob instr_id: 359089 is retired
^C
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "0x7fa7b5b40810" ./debug_sp.txt | grep -rni "finish"
bt_pa_included_2B_250310.txt:62339018:Warmup finished CPU 2 instructions: 320000003 cycles: 86516682 cumulative IPC: 3.699 (Simulation time: 16 hr 00 min 47 sec)
ft_pa_included_50M_250310.txt:1903492:Warmup finished CPU 4 instructions: 8000002 cycles: 3432910 cumulative IPC: 2.33 (Simulation time: 00 hr 14 min 57 sec)
ep_pa_included_100M_250310.txt:1114110:Warmup finished CPU 0 instructions: 16000002 cycles: 4000070 cumulative IPC: 4 (Simulation time: 00 hr 20 min 27 sec)
ep_pa_included_100M_250310.txt:1114111:Warmup finished CPU 2 instructions: 16000002 cycles: 4000070 cumulative IPC: 4 (Simulation time: 00 hr 20 min 27 sec)
ep_pa_included_100M_250310.txt:6579356:Simulation finished CPU 1 instructions: 80000003 cycles: 187329653 cumulative IPC: 0.4271 (Simulation time: 16 hr 10 min 35 sec)
cg_pa_included_1B_250310.txt:4409751:Warmup finished CPU 2 instructions: 160000002 cycles: 40000049 cumulative IPC: 4 (Simulation time: 06 hr 01 min 12 sec)
cg_pa_included_1B_250310.txt:4409752:Warmup finished CPU 4 instructions: 160000003 cycles: 40000049 cumulative IPC: 4 (Simulation time: 06 hr 01 min 12 sec)
^C
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "0x7fa7b5b40810" ./debug_sp.txt
2066476:[LQ] execute_load instr_id: 359089 vaddr: 0x7fa7b5b40810
2066477:[channel] do_add_queue instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
2067343:[TAG] initiate_tag_check instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 14690
2067345:[channel] do_add_queue instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
2067346:[TRANSLATE] do_issue_translation instr_id: 359089 paddr: 0x7fa7b5b40810 vaddr: 0x7fa7b5b40810 cycle: LOAD
2067508:[TAG] initiate_tag_check instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 14691
2067510:[cpu6_DTLB] try_hit instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 data: 0x0 set: 0 way: 3 (HIT) type: LOAD cycle: 14691
2067533:[cpu6_L1D_TRANSLATE] finish_translation p_page: 0x209008, paddr: 0x541afe2810 vaddr: 0x7fa7b5b40810 cycle: 14691
2067538:[cpu6_L1D] try_hit instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 data: 0x0 set: 32 way: 12 (MISS) type: LOAD cycle: 14691
2067539:[cpu6_L1D] handle_miss instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD local_prefetch: false cycle: 14691
2067540:[channel] do_add_queue instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD
2068871:[TAG] initiate_tag_check instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 14699
2068872:[cpu6_L2C] try_hit instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 data: 0x0 set: 160 way: 0 (HIT) type: LOAD cycle: 14699
2068875:[cpu6_L1D] handle_fill instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 set: 32 way: 10 type: LOAD prefetch_metadata: 0 cycle_enqueued: 14691 cycle: 14699
2069002:[LSQ] finish instr_id: 359089 full_address: 0x7fa7b5b40810 remain_mem_ops: 0 event_cycle: 0
3287682:[LQ] execute_load instr_id: 559012 vaddr: 0x7fa7b5b40810
3287683:[channel] do_add_queue instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
3288803:[TAG] initiate_tag_check instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 21674
3288806:[channel] do_add_queue instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
3288807:[TRANSLATE] do_issue_translation instr_id: 559012 paddr: 0x7fa7b5b40810 vaddr: 0x7fa7b5b40810 cycle: LOAD
3288880:[TAG] initiate_tag_check instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 21675
3288884:[cpu4_DTLB] try_hit instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 data: 0x0 set: 0 way: 4 (MISS) type: LOAD cycle: 21675
3288885:[cpu4_DTLB] handle_miss instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD local_prefetch: false cycle: 21675
3288886:[channel] do_add_queue instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
3289257:[TAG] initiate_tag_check instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 21677
3289258:[cpu4_STLB] try_hit instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 data: 0x0 set: 64 way: 0 (HIT) type: LOAD cycle: 21677
3289259:[cpu4_DTLB_MSHR] finish_packet instr_id: 559012 address: 0x7fa7b5b40810 data: 0x8390f8 type: LOAD to_finish: 1 event: 21677 current: 21677
3289260:[cpu4_DTLB] handle_fill instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 set: 0 way: 2 type: LOAD prefetch_metadata: 0 cycle_enqueued: 21675 cycle: 21677
3289429:[cpu4_L1D_TRANSLATE] finish_translation p_page: 0x8390f8, paddr: 0x541afe2810 vaddr: 0x7fa7b5b40810 cycle: 21678
3289433:[TAG] initiate_tag_check instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 21678
3289435:[cpu4_L1D] try_hit instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 data: 0x0 set: 32 way: 12 (MISS) type: LOAD cycle: 21678
3289436:[cpu4_L1D] handle_miss instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD local_prefetch: false cycle: 21678
3289437:[channel] do_add_queue instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD
3293790:[TAG] initiate_tag_check instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 21709
3293791:[cpu4_L2C] try_hit instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 data: 0x0 set: 160 way: 4 (HIT) type: LOAD cycle: 21709
3293815:[cpu4_L1D] handle_fill instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 set: 32 way: 7 type: LOAD prefetch_metadata: 0 cycle_enqueued: 21678 cycle: 21709
3293960:[LSQ] finish instr_id: 559012 full_address: 0x7fa7b5b40810 remain_mem_ops: 0 event_cycle: 0
^C
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "0x7fa7b5b40810" ./debug_sp.txt | grep "finish"
2067533:[cpu6_L1D_TRANSLATE] finish_translation p_page: 0x209008, paddr: 0x541afe2810 vaddr: 0x7fa7b5b40810 cycle: 14691
2069002:[LSQ] finish instr_id: 359089 full_address: 0x7fa7b5b40810 remain_mem_ops: 0 event_cycle: 0
3289259:[cpu4_DTLB_MSHR] finish_packet instr_id: 559012 address: 0x7fa7b5b40810 data: 0x8390f8 type: LOAD to_finish: 1 event: 21677 current: 21677
3289429:[cpu4_L1D_TRANSLATE] finish_translation p_page: 0x8390f8, paddr: 0x541afe2810 vaddr: 0x7fa7b5b40810 cycle: 21678
3293960:[LSQ] finish instr_id: 559012 full_address: 0x7fa7b5b40810 remain_mem_ops: 0 event_cycle: 0
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "0x7fa7b5b40810" ./debug_sp.txt | cpu6

Command 'cpu6' not found, did you mean:

  command 'cpu' from deb cpu (1.4.3-12)

Try: apt install <deb name>

^C
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "0x7fa7b5b40810" ./debug_sp.txt
2066476:[LQ] execute_load instr_id: 359089 vaddr: 0x7fa7b5b40810
2066477:[channel] do_add_queue instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
2067343:[TAG] initiate_tag_check instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 14690
2067345:[channel] do_add_queue instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
2067346:[TRANSLATE] do_issue_translation instr_id: 359089 paddr: 0x7fa7b5b40810 vaddr: 0x7fa7b5b40810 cycle: LOAD
2067508:[TAG] initiate_tag_check instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 14691
2067510:[cpu6_DTLB] try_hit instr_id: 359089 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 data: 0x0 set: 0 way: 3 (HIT) type: LOAD cycle: 14691
2067533:[cpu6_L1D_TRANSLATE] finish_translation p_page: 0x209008, paddr: 0x541afe2810 vaddr: 0x7fa7b5b40810 cycle: 14691
2067538:[cpu6_L1D] try_hit instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 data: 0x0 set: 32 way: 12 (MISS) type: LOAD cycle: 14691
2067539:[cpu6_L1D] handle_miss instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD local_prefetch: false cycle: 14691
2067540:[channel] do_add_queue instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD
2068871:[TAG] initiate_tag_check instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 14699
2068872:[cpu6_L2C] try_hit instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 data: 0x0 set: 160 way: 0 (HIT) type: LOAD cycle: 14699
2068875:[cpu6_L1D] handle_fill instr_id: 359089 address: 0x541afe2810 v_address: 0x7fa7b5b40810 set: 32 way: 10 type: LOAD prefetch_metadata: 0 cycle_enqueued: 14691 cycle: 14699
2069002:[LSQ] finish instr_id: 359089 full_address: 0x7fa7b5b40810 remain_mem_ops: 0 event_cycle: 0
3287682:[LQ] execute_load instr_id: 559012 vaddr: 0x7fa7b5b40810
3287683:[channel] do_add_queue instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
3288803:[TAG] initiate_tag_check instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 21674
3288806:[channel] do_add_queue instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
3288807:[TRANSLATE] do_issue_translation instr_id: 559012 paddr: 0x7fa7b5b40810 vaddr: 0x7fa7b5b40810 cycle: LOAD
3288880:[TAG] initiate_tag_check instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 21675
3288884:[cpu4_DTLB] try_hit instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 data: 0x0 set: 0 way: 4 (MISS) type: LOAD cycle: 21675
3288885:[cpu4_DTLB] handle_miss instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD local_prefetch: false cycle: 21675
3288886:[channel] do_add_queue instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD
3289257:[TAG] initiate_tag_check instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 21677
3289258:[cpu4_STLB] try_hit instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 data: 0x0 set: 64 way: 0 (HIT) type: LOAD cycle: 21677
3289259:[cpu4_DTLB_MSHR] finish_packet instr_id: 559012 address: 0x7fa7b5b40810 data: 0x8390f8 type: LOAD to_finish: 1 event: 21677 current: 21677
3289260:[cpu4_DTLB] handle_fill instr_id: 559012 address: 0x7fa7b5b40810 v_address: 0x7fa7b5b40810 set: 0 way: 2 type: LOAD prefetch_metadata: 0 cycle_enqueued: 21675 cycle: 21677
3289429:[cpu4_L1D_TRANSLATE] finish_translation p_page: 0x8390f8, paddr: 0x541afe2810 vaddr: 0x7fa7b5b40810 cycle: 21678
3289433:[TAG] initiate_tag_check instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 21678
3289435:[cpu4_L1D] try_hit instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 data: 0x0 set: 32 way: 12 (MISS) type: LOAD cycle: 21678
3289436:[cpu4_L1D] handle_miss instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD local_prefetch: false cycle: 21678
3289437:[channel] do_add_queue instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD
3293790:[TAG] initiate_tag_check instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 type: LOAD response_requested: true event: 21709
3293791:[cpu4_L2C] try_hit instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 data: 0x0 set: 160 way: 4 (HIT) type: LOAD cycle: 21709
3293815:[cpu4_L1D] handle_fill instr_id: 559012 address: 0x541afe2810 v_address: 0x7fa7b5b40810 set: 32 way: 7 type: LOAD prefetch_metadata: 0 cycle_enqueued: 21678 cycle: 21709
3293960:[LSQ] finish instr_id: 559012 full_address: 0x7fa7b5b40810 remain_mem_ops: 0 event_cycle: 0
^C
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "51970992" ./debug_sp.txt


mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "1438807" ./debug_sp.txt
8758037:[DISPATCH] do_memory_scheduling instr_id: 1438807 loads: 1 stores: 0
8758807:[LQ] execute_load instr_id: 1438807 vaddr: 0x7fa7dd173ad0
8758808:[channel] do_add_queue instr_id: 1438807 address: 0x7fa7dd173ad0 v_address: 0x7fa7dd173ad0 type: LOAD
8761379:[ROB] do_execution instr_id: 1438807 event_cycle: 50877
177755664:[cpu7_ROB] entry: 126 instr_id: 1438807 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 50877
177755928:[cpu7_LQ] entry:  37 instr_id: 1438807 address: 0x7fa7dd173ad0 fetch_issued: true event_cycle: 50877 waits on 


======= 1번
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "1438499" ./debug_sp.txt
8756136:[DISPATCH] do_memory_scheduling instr_id: 1438499 loads: 1 stores: 0
8756428:[LQ] execute_load instr_id: 1438499 vaddr: 0x7fa7dd173af0
8756429:[channel] do_add_queue instr_id: 1438499 address: 0x7fa7dd173af0 v_address: 0x7fa7dd173af0 type: LOAD
8758801:[ROB] do_execution instr_id: 1438499 event_cycle: 50864
177755611:[cpu7_ROB] entry:  73 instr_id: 1438499 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 50864
177755894:[cpu7_LQ] entry:   3 instr_id: 1438499 address: 0x7fa7dd173af0 fetch_issued: true event_cycle: 50864 waits on -

======= 2번
8757469:[DISPATCH] do_memory_scheduling instr_id: 1438710 loads: 1 stores: 0
8757551:[LQ] execute_load instr_id: 1438710 vaddr: 0x7fa7dd173ac0
8757552:[channel] do_add_queue instr_id: 1438710 address: 0x7fa7dd173ac0 v_address: 0x7fa7dd173ac0 type: LOAD
8758182:[TAG] initiate_tag_check instr_id: 1438710 address: 0x7fa7dd173ac0 v_address: 0x7fa7dd173ac0 type: LOAD response_requested: true event: 50861
8758185:[channel] do_add_queue instr_id: 1438710 address: 0x7fa7dd173ac0 v_address: 0x7fa7dd173ac0 type: LOAD
8758186:[TRANSLATE] do_issue_translation instr_id: 1438710 paddr: 0x7fa7dd173ac0 vaddr: 0x7fa7dd173ac0 cycle: LOAD
8758403:[TAG] initiate_tag_check instr_id: 1438710 address: 0x7fa7dd173ac0 v_address: 0x7fa7dd173ac0 type: LOAD response_requested: true event: 50862
8758405:[cpu7_DTLB] try_hit instr_id: 1438710 address: 0x7fa7dd173ac0 v_address: 0x7fa7dd173ac0 data: 0x0 set: 3 way: 2 (HIT) type: LOAD cycle: 50862
8758656:[TAG] initiate_tag_check instr_id: 1438710 address: 0x4adda27ac0 v_address: 0x7fa7dd173ac0 type: LOAD response_requested: true event: 50863
8758852:[cpu7_L1D] try_hit instr_id: 1438710 address: 0x4adda27ac0 v_address: 0x7fa7dd173ac0 data: 0x0 set: 43 way: 12 (MISS) type: LOAD cycle: 50864
8758853:[cpu7_L1D] handle_miss instr_id: 1438710 address: 0x4adda27ac0 v_address: 0x7fa7dd173ac0 type: LOAD local_prefetch: false cycle: 50864
8760624:[ROB] do_execution instr_id: 1438710 event_cycle: 50873
177755647:[cpu7_ROB] entry: 109 instr_id: 1438710 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 50873
177755902:[cpu7_LQ] entry:  11 instr_id: 1438710 address: 0x7fa7dd173ac0 fetch_issued: true event_cycle: 50873 waits on -


======= 3번
8755230:[DISPATCH] do_memory_scheduling instr_id: 1438356 loads: 1 stores: 0
8755288:[LQ] execute_load instr_id: 1438356 vaddr: 0x7fa7dd173af8
8755289:[channel] do_add_queue instr_id: 1438356 address: 0x7fa7dd173af8 v_address: 0x7fa7dd173af8 type: LOAD
8757452:[ROB] do_execution instr_id: 1438356 event_cycle: 50857
177755582:[cpu7_ROB] entry:  44 instr_id: 1438356 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 50857
177755904:[cpu7_LQ] entry:  13 instr_id: 1438356 address: 0x7fa7dd173af8 fetch_issued: true event_cycle: 50857 waits on -



mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "1437884" ./debug_sp.txt
8753760:[DISPATCH] do_memory_scheduling instr_id: 1437884 loads: 1 stores: 0
8754698:[LQ] execute_load instr_id: 1437884 vaddr: 0x7fa7dd173ac8
8754699:[channel] do_add_queue instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 type: LOAD
8755216:[ROB] do_execution instr_id: 1437884 event_cycle: 50846
8757052:[TAG] initiate_tag_check instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 type: LOAD response_requested: true event: 50855
8757054:[channel] do_add_queue instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 type: LOAD
8757055:[TRANSLATE] do_issue_translation instr_id: 1437884 paddr: 0x7fa7dd173ac8 vaddr: 0x7fa7dd173ac8 cycle: LOAD
8757129:[TAG] initiate_tag_check instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 type: LOAD response_requested: true event: 50856
8757131:[cpu7_DTLB] try_hit instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 data: 0x0 set: 3 way: 2 (HIT) type: LOAD cycle: 50856
8757182:[cpu7_L1D] try_hit instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 data: 0x0 set: 43 way: 12 (MISS) type: LOAD cycle: 50856
8757183:[cpu7_L1D] handle_miss instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD local_prefetch: false cycle: 50856
8757184:[channel] do_add_queue instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD
8757570:[TAG] initiate_tag_check instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD response_requested: true event: 50858
8757571:[cpu7_L2C] try_hit instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 data: 0x0 set: 491 way: 16 (MISS) type: LOAD cycle: 50858
8757572:[cpu7_L2C] handle_miss instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD local_prefetch: false cycle: 50858
8757573:[channel] do_add_queue instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD
8794127:[TAG] initiate_tag_check instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD response_requested: true event: 26595
8794128:[LLC_3] try_hit instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 data: 0x0 set: 491 way: 13 (HIT) type: LOAD cycle: 26595
8794270:[cpu7_L2C_MSHR] finish_packet instr_id: 1437884 address: 0x4adda27ac8 data: 0x0 type: LOAD to_finish: 1 event: 51063 current: 51063
8794271:[cpu7_L2C] handle_fill instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 set: 491 way: 2 type: LOAD prefetch_metadata: 0 cycle_enqueued: 50858 cycle: 51063
177755538:[cpu7_ROB] entry:   0 instr_id: 1437884 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 50846
177755921:[cpu7_LQ] entry:  30 instr_id: 1437884 address: 0x7fa7dd173ac8 fetch_issued: true event_cycle: 50846 waits on -

mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "1438298" ./debug_sp.txt
8754700:[DISPATCH] do_memory_scheduling instr_id: 1438298 loads: 1 stores: 0
8756614:[ROB] do_execution instr_id: 1438298 event_cycle: 50853
8759114:[LQ] execute_load instr_id: 1438298 vaddr: 0x7fa7dd173ac0
8759115:[channel] do_add_queue instr_id: 1438298 address: 0x7fa7dd173ac0 v_address: 0x7fa7dd173ac0 type: LOAD
8760003:[TAG] initiate_tag_check instr_id: 1438298 address: 0x7fa7dd173ac0 v_address: 0x7fa7dd173ac0 type: LOAD response_requested: true event: 50870
8760006:[channel] do_add_queue instr_id: 1438298 address: 0x7fa7dd173ac0 v_address: 0x7fa7dd173ac0 type: LOAD
8760007:[TRANSLATE] do_issue_translation instr_id: 1438298 paddr: 0x7fa7dd173ac0 vaddr: 0x7fa7dd173ac0 cycle: LOAD
8760053:[TAG] initiate_tag_check instr_id: 1438298 address: 0x7fa7dd173ac0 v_address: 0x7fa7dd173ac0 type: LOAD response_requested: true event: 50870
8760055:[cpu7_DTLB] try_hit instr_id: 1438298 address: 0x7fa7dd173ac0 v_address: 0x7fa7dd173ac0 data: 0x0 set: 3 way: 2 (HIT) type: LOAD cycle: 50870
8760171:[cpu7_L1D] try_hit instr_id: 1438298 address: 0x4adda27ac0 v_address: 0x7fa7dd173ac0 data: 0x0 set: 43 way: 12 (MISS) type: LOAD cycle: 50871
8760172:[cpu7_L1D] handle_miss instr_id: 1438298 address: 0x4adda27ac0 v_address: 0x7fa7dd173ac0 type: LOAD local_prefetch: false cycle: 50871
177755568:[cpu7_ROB] entry:  30 instr_id: 1438298 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 50853
177755934:[cpu7_LQ] entry:  43 instr_id: 1438298 address: 0x7fa7dd173ac0 fetch_issued: true event_cycle: 50853 waits on -


mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "7794718" ./debug_sp.txt
42401769:[DISPATCH] do_memory_scheduling instr_id: 7794718 loads: 2 stores: 0
42401886:[LQ] execute_load instr_id: 7794718 vaddr: 0x7fa5c94ef008
42401887:[channel] do_add_queue instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 type: LOAD
42401938:[LQ] execute_load instr_id: 7794718 vaddr: 0x7fa6bdade008
42401939:[channel] do_add_queue instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 type: LOAD
42404046:[TAG] initiate_tag_check instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 type: LOAD response_requested: true event: 314319
42404047:[channel] do_add_queue instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 type: LOAD
42404048:[TRANSLATE] do_issue_translation instr_id: 7794718 paddr: 0x7fa5c94ef008 vaddr: 0x7fa5c94ef008 cycle: LOAD
42404055:[TAG] initiate_tag_check instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 type: LOAD response_requested: true event: 314319
42404057:[cpu2_DTLB] try_hit instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 data: 0x0 set: 15 way: 4 (MISS) type: LOAD cycle: 314319
42404058:[cpu2_DTLB] handle_miss instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 type: LOAD local_prefetch: false cycle: 314319
42404059:[channel] do_add_queue instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 type: LOAD
42404146:[TAG] initiate_tag_check instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 type: LOAD response_requested: true event: 314320
42404147:[cpu2_STLB] try_hit instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 data: 0x0 set: 111 way: 12 (MISS) type: LOAD cycle: 314320
42404148:[cpu2_STLB] handle_miss instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 type: LOAD local_prefetch: false cycle: 314320
42404149:[channel] do_add_queue instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 type: LOAD
42404288:[TAG] initiate_tag_check instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 type: LOAD response_requested: true event: 314321
42404289:[channel] do_add_queue instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 type: LOAD
42404290:[TRANSLATE] do_issue_translation instr_id: 7794718 paddr: 0x7fa6bdade008 vaddr: 0x7fa6bdade008 cycle: LOAD
42404366:[TAG] initiate_tag_check instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 type: LOAD response_requested: true event: 314322
42404368:[cpu2_DTLB] try_hit instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 data: 0x0 set: 14 way: 4 (MISS) type: LOAD cycle: 314322
42404369:[cpu2_DTLB] handle_miss instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 type: LOAD local_prefetch: false cycle: 314322
42404370:[channel] do_add_queue instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 type: LOAD
42404409:[TAG] initiate_tag_check instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 type: LOAD response_requested: true event: 314323
42404410:[cpu2_STLB] try_hit instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 data: 0x0 set: 94 way: 12 (MISS) type: LOAD cycle: 314323
42404411:[cpu2_STLB] handle_miss instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 type: LOAD local_prefetch: false cycle: 314323
42404412:[channel] do_add_queue instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 type: LOAD
42405705:[cpu2_STLB_MSHR] finish_packet instr_id: 7794718 address: 0x7fa5c94ef008 data: 0x4d3a008 type: LOAD to_finish: 1 event: 314335 current: 314335
42405706:[cpu2_STLB] handle_fill instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 set: 111 way: 1 type: LOAD prefetch_metadata: 0 cycle_enqueued: 314320 cycle: 314335
42405866:[cpu2_DTLB_MSHR] finish_packet instr_id: 7794718 address: 0x7fa5c94ef008 data: 0x4d3a008 type: LOAD to_finish: 2 event: 314336 current: 314336
42405868:[cpu2_DTLB] handle_fill instr_id: 7794718 address: 0x7fa5c94ef008 v_address: 0x7fa5c94ef008 set: 15 way: 1 type: LOAD prefetch_metadata: 0 cycle_enqueued: 314319 cycle: 314336
42405962:[TAG] initiate_tag_check instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 type: LOAD response_requested: true event: 314337
42405967:[cpu2_L1D] try_hit instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 data: 0x0 set: 0 way: 12 (MISS) type: LOAD cycle: 314337
42405968:[cpu2_L1D] handle_miss instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 type: LOAD local_prefetch: false cycle: 314337
42405969:[channel] do_add_queue instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 type: LOAD
42405998:[TAG] initiate_tag_check instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 type: LOAD response_requested: true event: 314337
42405999:[cpu2_L2C] try_hit instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 data: 0x0 set: 1536 way: 16 (MISS) type: LOAD cycle: 314337
42406000:[cpu2_L2C] handle_miss instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 type: LOAD local_prefetch: false cycle: 314337
42406001:[channel] do_add_queue instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 type: LOAD
42406161:[cpu2_STLB_MSHR] finish_packet instr_id: 7794718 address: 0x7fa6bdade008 data: 0x4d3b008 type: LOAD to_finish: 1 event: 314339 current: 314339
42406162:[cpu2_STLB] handle_fill instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 set: 94 way: 6 type: LOAD prefetch_metadata: 0 cycle_enqueued: 314323 cycle: 314339
42406309:[cpu2_DTLB_MSHR] finish_packet instr_id: 7794718 address: 0x7fa6bdade008 data: 0x4d3b008 type: LOAD to_finish: 1 event: 314340 current: 314340
42406310:[cpu2_DTLB] handle_fill instr_id: 7794718 address: 0x7fa6bdade008 v_address: 0x7fa6bdade008 set: 14 way: 2 type: LOAD prefetch_metadata: 0 cycle_enqueued: 314322 cycle: 314340
42406331:[TAG] initiate_tag_check instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 type: LOAD response_requested: true event: 163719
42406332:[LLC_1] try_hit instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 data: 0x0 set: 512 way: 15 (MISS) type: LOAD cycle: 163719
42406333:[LLC_1] handle_miss instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 type: LOAD local_prefetch: false cycle: 163719
42406334:[channel] do_add_queue instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 type: LOAD
42406338:[TAG] initiate_tag_check instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa6bdade008 type: LOAD response_requested: true event: 314341
42406340:[cpu2_L1D] try_hit instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa6bdade008 data: 0x0 set: 0 way: 12 (MISS) type: LOAD cycle: 314341
42406341:[cpu2_L1D] handle_miss instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa6bdade008 type: LOAD local_prefetch: false cycle: 314341
42406552:[LLC_1_MSHR] finish_packet instr_id: 7794718 address: 0x524a9b8008 data: 0x0 type: LOAD to_finish: 1 event: 163720 current: 163720
42406553:[LLC_1] handle_fill instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 set: 512 way: 12 type: LOAD prefetch_metadata: 0 cycle_enqueued: 163719 cycle: 163720
42406610:[cpu2_L2C_MSHR] finish_packet instr_id: 7794718 address: 0x524a9b8008 data: 0x0 type: LOAD to_finish: 1 event: 314343 current: 314343
42406611:[cpu2_L2C] handle_fill instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa5c94ef008 set: 1536 way: 11 type: LOAD prefetch_metadata: 0 cycle_enqueued: 314337 cycle: 314343
42406625:[cpu2_L1D_MSHR] finish_packet instr_id: 7794718 address: 0x524a9b8008 data: 0x0 type: LOAD to_finish: 1 event: 314343 current: 314343
42406626:[cpu2_L1D] handle_fill instr_id: 7794718 address: 0x524a9b8008 v_address: 0x7fa6bdade008 set: 0 way: 4 type: LOAD prefetch_metadata: 0 cycle_enqueued: 314341 cycle: 314343
42406663:[LSQ] finish instr_id: 7794718 full_address: 0x7fa6bdade008 remain_mem_ops: 1 event_cycle: 0
42410525:[ROB] do_execution instr_id: 7794718 event_cycle: 314381
177756279:[cpu2_ROB] entry:   0 instr_id: 7794718 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 314381
177756633:[cpu2_LQ] entry:   1 instr_id: 7794718 address: 0x7fa5c94ef008 fetch_issued: true event_cycle: 314381 waits on -


mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "4573832" ./debug_sp.txt
25776640:[DISPATCH] do_memory_scheduling instr_id: 4573832 loads: 1 stores: 0
25776821:[LQ] execute_load instr_id: 4573832 vaddr: 0x7fa7650fbd60
25776822:[channel] do_add_queue instr_id: 4573832 address: 0x7fa7650fbd60 v_address: 0x7fa7650fbd60 type: LOAD
25778336:[TAG] initiate_tag_check instr_id: 4573832 address: 0x7fa7650fbd60 v_address: 0x7fa7650fbd60 type: LOAD response_requested: true event: 178350
25778338:[channel] do_add_queue instr_id: 4573832 address: 0x7fa7650fbd60 v_address: 0x7fa7650fbd60 type: LOAD
25778339:[TRANSLATE] do_issue_translation instr_id: 4573832 paddr: 0x7fa7650fbd60 vaddr: 0x7fa7650fbd60 cycle: LOAD
25778415:[TAG] initiate_tag_check instr_id: 4573832 address: 0x7fa7650fbd60 v_address: 0x7fa7650fbd60 type: LOAD response_requested: true event: 178350
25778419:[cpu3_DTLB] try_hit instr_id: 4573832 address: 0x7fa7650fbd60 v_address: 0x7fa7650fbd60 data: 0x0 set: 11 way: 0 (HIT) type: LOAD cycle: 178350
25778511:[cpu3_L1D] try_hit instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 data: 0x0 set: 53 way: 12 (MISS) type: LOAD cycle: 178351
25778512:[cpu3_L1D] handle_miss instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 type: LOAD local_prefetch: false cycle: 178351
25778513:[channel] do_add_queue instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 type: LOAD
25778837:[ROB] do_execution instr_id: 4573832 event_cycle: 178353
25779315:[TAG] initiate_tag_check instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 type: LOAD response_requested: true event: 178357
25779316:[cpu3_L2C] try_hit instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 data: 0x0 set: 885 way: 16 (MISS) type: LOAD cycle: 178357
25779317:[cpu3_L2C] handle_miss instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 type: LOAD local_prefetch: false cycle: 178357
25779318:[channel] do_add_queue instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 type: LOAD
25845345:[TAG] initiate_tag_check instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 type: LOAD response_requested: true event: 93148
25845346:[LLC_1] try_hit instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 data: 0x0 set: 885 way: 15 (MISS) type: LOAD cycle: 93148
25845347:[LLC_1] handle_miss instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 type: LOAD local_prefetch: false cycle: 93148
25845348:[channel] do_add_queue instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 type: LOAD
25845574:[LLC_1_MSHR] finish_packet instr_id: 4573832 address: 0x1a1100dd60 data: 0x0 type: LOAD to_finish: 1 event: 93149 current: 93149
25845575:[LLC_1] handle_fill instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 set: 885 way: 2 type: LOAD prefetch_metadata: 0 cycle_enqueued: 93148 cycle: 93149
25845652:[cpu3_L2C_MSHR] finish_packet instr_id: 4573832 address: 0x1a1100dd60 data: 0x0 type: LOAD to_finish: 1 event: 178847 current: 178847
25845653:[cpu3_L2C] handle_fill instr_id: 4573832 address: 0x1a1100dd60 v_address: 0x7fa7650fbd60 set: 885 way: 4 type: LOAD prefetch_metadata: 0 cycle_enqueued: 178357 cycle: 178847
177756981:[cpu3_ROB] entry:   0 instr_id: 4573832 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 178353
177757366:[cpu3_LQ] entry:  32 instr_id: 4573832 address: 0x7fa7650fbd60 fetch_issued: true event_cycle: 178353 waits on -


mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "1660282" ./debug_sp.txt
10108117:[DISPATCH] do_memory_scheduling instr_id: 1660282 loads: 1 stores: 0
10108340:[LQ] execute_load instr_id: 1660282 vaddr: 0x7fa7a3481c38
10108341:[channel] do_add_queue instr_id: 1660282 address: 0x7fa7a3481c38 v_address: 0x7fa7a3481c38 type: LOAD
10114387:[ROB] do_execution instr_id: 1660282 event_cycle: 58218
10119413:[TAG] initiate_tag_check instr_id: 1660282 address: 0x7fa7a3481c38 v_address: 0x7fa7a3481c38 type: LOAD response_requested: true event: 58243
10119416:[channel] do_add_queue instr_id: 1660282 address: 0x7fa7a3481c38 v_address: 0x7fa7a3481c38 type: LOAD
10119417:[TRANSLATE] do_issue_translation instr_id: 1660282 paddr: 0x7fa7a3481c38 vaddr: 0x7fa7a3481c38 cycle: LOAD
10119731:[TAG] initiate_tag_check instr_id: 1660282 address: 0x7fa7a3481c38 v_address: 0x7fa7a3481c38 type: LOAD response_requested: true event: 58244
10119733:[cpu6_DTLB] try_hit instr_id: 1660282 address: 0x7fa7a3481c38 v_address: 0x7fa7a3481c38 data: 0x0 set: 1 way: 2 (HIT) type: LOAD cycle: 58244
10119901:[TAG] initiate_tag_check instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 type: LOAD response_requested: true event: 58245
10119908:[cpu6_L1D] try_hit instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 data: 0x0 set: 48 way: 12 (MISS) type: LOAD cycle: 58245
10119909:[cpu6_L1D] handle_miss instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 type: LOAD local_prefetch: false cycle: 58245
10119910:[channel] do_add_queue instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 type: LOAD
10122056:[TAG] initiate_tag_check instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 type: LOAD response_requested: true event: 58255
10122057:[cpu6_L2C] try_hit instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 data: 0x0 set: 1904 way: 16 (MISS) type: LOAD cycle: 58255
10122058:[cpu6_L2C] handle_miss instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 type: LOAD local_prefetch: false cycle: 58255
10122059:[channel] do_add_queue instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 type: LOAD
10122669:[TAG] initiate_tag_check instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 type: LOAD response_requested: true event: 30343
10122670:[LLC_3] try_hit instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 data: 0x0 set: 880 way: 15 (MISS) type: LOAD cycle: 30343
10122671:[LLC_3] handle_miss instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 type: LOAD local_prefetch: false cycle: 30343
10122672:[channel] do_add_queue instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 type: LOAD
10123060:[LLC_3_MSHR] finish_packet instr_id: 1660282 address: 0x537917dc38 data: 0x0 type: LOAD to_finish: 1 event: 30344 current: 30344
10123061:[LLC_3] handle_fill instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 set: 880 way: 6 type: LOAD prefetch_metadata: 0 cycle_enqueued: 30343 cycle: 30344
10123213:[cpu6_L2C_MSHR] finish_packet instr_id: 1660282 address: 0x537917dc38 data: 0x0 type: LOAD to_finish: 1 event: 58261 current: 58261
10123214:[cpu6_L2C] handle_fill instr_id: 1660282 address: 0x537917dc38 v_address: 0x7fa7a3481c38 set: 1904 way: 8 type: LOAD prefetch_metadata: 0 cycle_enqueued: 58255 cycle: 58261
177757715:[cpu6_ROB] entry:   0 instr_id: 1660282 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 58218
177758169:[cpu6_LQ] entry: 101 instr_id: 1660282 address: 0x7fa7a3481c38 fetch_issued: true event_cycle: 58218 waits on -



mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "19771865" ./debug_sp.txt
92643154:[DISPATCH] do_memory_scheduling instr_id: 19771865 loads: 1 stores: 0
92643689:[LQ] execute_load instr_id: 19771865 vaddr: 0x7fa512239570
92643690:[channel] do_add_queue instr_id: 19771865 address: 0x7fa512239570 v_address: 0x7fa512239570 type: LOAD
92645393:[TAG] initiate_tag_check instr_id: 19771865 address: 0x7fa512239570 v_address: 0x7fa512239570 type: LOAD response_requested: true event: 923987
92645396:[channel] do_add_queue instr_id: 19771865 address: 0x7fa512239570 v_address: 0x7fa512239570 type: LOAD
92645397:[TRANSLATE] do_issue_translation instr_id: 19771865 paddr: 0x7fa512239570 vaddr: 0x7fa512239570 cycle: LOAD
92645561:[TAG] initiate_tag_check instr_id: 19771865 address: 0x7fa512239570 v_address: 0x7fa512239570 type: LOAD response_requested: true event: 923988
92645563:[cpu4_DTLB] try_hit instr_id: 19771865 address: 0x7fa512239570 v_address: 0x7fa512239570 data: 0x0 set: 9 way: 3 (HIT) type: LOAD cycle: 923988
92645724:[TAG] initiate_tag_check instr_id: 19771865 address: 0x2148d6e570 v_address: 0x7fa512239570 type: LOAD response_requested: true event: 923990
92645982:[cpu4_L1D] try_hit instr_id: 19771865 address: 0x2148d6e570 v_address: 0x7fa512239570 data: 0x0 set: 21 way: 12 (MISS) type: LOAD cycle: 923993
92645983:[cpu4_L1D] handle_miss instr_id: 19771865 address: 0x2148d6e570 v_address: 0x7fa512239570 type: LOAD local_prefetch: false cycle: 923993
92645984:[channel] do_add_queue instr_id: 19771865 address: 0x2148d6e570 v_address: 0x7fa512239570 type: LOAD
92646866:[ROB] do_execution instr_id: 19771865 event_cycle: 924004
92648717:[TAG] initiate_tag_check instr_id: 19771865 address: 0x2148d6e570 v_address: 0x7fa512239570 type: LOAD response_requested: true event: 924030
92648718:[cpu4_L2C] try_hit instr_id: 19771865 address: 0x2148d6e570 v_address: 0x7fa512239570 data: 0x0 set: 917 way: 1 (HIT) type: LOAD cycle: 924030
177758424:[cpu4_ROB] entry:   0 instr_id: 19771865 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 924004
177758863:[cpu4_LQ] entry:  86 instr_id: 19771865 address: 0x7fa512239570 fetch_issued: true event_cycle: 924004 waits on -


mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "16496933" ./debug_sp.txt
79440221:[DISPATCH] do_memory_scheduling instr_id: 16496933 loads: 1 stores: 0
79440387:[LQ] execute_load instr_id: 16496933 vaddr: 0x7fa6fec482c0
79440388:[channel] do_add_queue instr_id: 16496933 address: 0x7fa6fec482c0 v_address: 0x7fa6fec482c0 type: LOAD
79442650:[TAG] initiate_tag_check instr_id: 16496933 address: 0x7fa6fec482c0 v_address: 0x7fa6fec482c0 type: LOAD response_requested: true event: 754614
79442653:[channel] do_add_queue instr_id: 16496933 address: 0x7fa6fec482c0 v_address: 0x7fa6fec482c0 type: LOAD
79442654:[TRANSLATE] do_issue_translation instr_id: 16496933 paddr: 0x7fa6fec482c0 vaddr: 0x7fa6fec482c0 cycle: LOAD
79442685:[ROB] do_execution instr_id: 16496933 event_cycle: 754614
79442725:[TAG] initiate_tag_check instr_id: 16496933 address: 0x7fa6fec482c0 v_address: 0x7fa6fec482c0 type: LOAD response_requested: true event: 754615
79442729:[cpu5_DTLB] try_hit instr_id: 16496933 address: 0x7fa6fec482c0 v_address: 0x7fa6fec482c0 data: 0x0 set: 8 way: 4 (MISS) type: LOAD cycle: 754615
79442730:[cpu5_DTLB] handle_miss instr_id: 16496933 address: 0x7fa6fec482c0 v_address: 0x7fa6fec482c0 type: LOAD local_prefetch: false cycle: 754615
79442731:[channel] do_add_queue instr_id: 16496933 address: 0x7fa6fec482c0 v_address: 0x7fa6fec482c0 type: LOAD
79442829:[TAG] initiate_tag_check instr_id: 16496933 address: 0x7fa6fec482c0 v_address: 0x7fa6fec482c0 type: LOAD response_requested: true event: 754616
79442830:[cpu5_STLB] try_hit instr_id: 16496933 address: 0x7fa6fec482c0 v_address: 0x7fa6fec482c0 data: 0x0 set: 72 way: 0 (HIT) type: LOAD cycle: 754616
79442879:[cpu5_DTLB_MSHR] finish_packet instr_id: 16496933 address: 0x7fa6fec482c0 data: 0x84ac688 type: LOAD to_finish: 1 event: 754616 current: 754616
79442880:[cpu5_DTLB] handle_fill instr_id: 16496933 address: 0x7fa6fec482c0 v_address: 0x7fa6fec482c0 set: 8 way: 1 type: LOAD prefetch_metadata: 0 cycle_enqueued: 754615 cycle: 754616
79442896:[TAG] initiate_tag_check instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD response_requested: true event: 754616
79443016:[cpu5_L1D] try_hit instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 data: 0x0 set: 11 way: 12 (MISS) type: LOAD cycle: 754617
79443017:[cpu5_L1D] handle_miss instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD local_prefetch: false cycle: 754617
79443018:[channel] do_add_queue instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD
79469616:[TAG] initiate_tag_check instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD response_requested: true event: 754926
79471694:[cpu5_L2C] try_hit instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 data: 0x0 set: 1483 way: 16 (MISS) type: LOAD cycle: 754947
79471695:[cpu5_L2C] handle_miss instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD local_prefetch: false cycle: 754947
79471696:[channel] do_add_queue instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD FULL
79471786:[cpu5_L2C] try_hit instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 data: 0x0 set: 1483 way: 16 (MISS) type: LOAD cycle: 754948
79471787:[cpu5_L2C] handle_miss instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD local_prefetch: false cycle: 754948
79471788:[channel] do_add_queue instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD FULL
79471837:[cpu5_L2C] try_hit instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 data: 0x0 set: 1483 way: 16 (MISS) type: LOAD cycle: 754949
79471838:[cpu5_L2C] handle_miss instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD local_prefetch: false cycle: 754949
79471839:[channel] do_add_queue instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD FULL
79471926:[cpu5_L2C] try_hit instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 data: 0x0 set: 1483 way: 16 (MISS) type: LOAD cycle: 754950
79471927:[cpu5_L2C] handle_miss instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD local_prefetch: false cycle: 754950
79471928:[channel] do_add_queue instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD FULL
79472050:[cpu5_L2C] try_hit instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 data: 0x0 set: 1483 way: 16 (MISS) type: LOAD cycle: 754951
79472051:[cpu5_L2C] handle_miss instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD local_prefetch: false cycle: 754951
79472052:[channel] do_add_queue instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD FULL
79472152:[cpu5_L2C] try_hit instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 data: 0x0 set: 1483 way: 16 (MISS) type: LOAD cycle: 754952
79472153:[cpu5_L2C] handle_miss instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD local_prefetch: false cycle: 754952
79472154:[channel] do_add_queue instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD FULL
79472194:[cpu5_L2C] try_hit instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 data: 0x0 set: 1483 way: 16 (MISS) type: LOAD cycle: 754953
79472195:[cpu5_L2C] handle_miss instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD local_prefetch: false cycle: 754953
79472196:[channel] do_add_queue instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD FULL
79472282:[cpu5_L2C] try_hit instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 data: 0x0 set: 1483 way: 16 (MISS) type: LOAD cycle: 754954
79472283:[cpu5_L2C] handle_miss instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD local_prefetch: false cycle: 754954
79472284:[channel] do_add_queue instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD
79515399:[TAG] initiate_tag_check instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD response_requested: true event: 393458
79515400:[LLC_2] try_hit instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 data: 0x0 set: 459 way: 15 (MISS) type: LOAD cycle: 393458
79515401:[LLC_2] handle_miss instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD local_prefetch: false cycle: 393458
79515402:[channel] do_add_queue instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 type: LOAD
79515568:[LLC_2_MSHR] finish_packet instr_id: 16496933 address: 0x20698172c0 data: 0x0 type: LOAD to_finish: 1 event: 393459 current: 393459
79515569:[LLC_2] handle_fill instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 set: 459 way: 11 type: LOAD prefetch_metadata: 0 cycle_enqueued: 393458 cycle: 393459
79515602:[cpu5_L2C_MSHR] finish_packet instr_id: 16496933 address: 0x20698172c0 data: 0x0 type: LOAD to_finish: 1 event: 755442 current: 755442
79515603:[cpu5_L2C] handle_fill instr_id: 16496933 address: 0x20698172c0 v_address: 0x7fa6fec482c0 set: 1483 way: 6 type: LOAD prefetch_metadata: 0 cycle_enqueued: 754954 cycle: 755442
177759097:[cpu5_ROB] entry:   0 instr_id: 16496933 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 754614
177759530:[cpu5_LQ] entry:  80 instr_id: 16496933 address: 0x7fa6fec482c0 fetch_issued: true event_cycle: 754614 waits on -


mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "48363681" ./debug_sp.txt
169185825:[DISPATCH] do_memory_scheduling instr_id: 48363681 loads: 1 stores: 0
169185944:[LQ] execute_load instr_id: 48363681 vaddr: 0x7fa76521c080
169185945:[channel] do_add_queue instr_id: 48363681 address: 0x7fa76521c080 v_address: 0x7fa76521c080 type: LOAD
169187104:[TAG] initiate_tag_check instr_id: 48363681 address: 0x7fa76521c080 v_address: 0x7fa76521c080 type: LOAD response_requested: true event: 2751602
169187105:[channel] do_add_queue instr_id: 48363681 address: 0x7fa76521c080 v_address: 0x7fa76521c080 type: LOAD
169187106:[TRANSLATE] do_issue_translation instr_id: 48363681 paddr: 0x7fa76521c080 vaddr: 0x7fa76521c080 cycle: LOAD
169187116:[TAG] initiate_tag_check instr_id: 48363681 address: 0x7fa76521c080 v_address: 0x7fa76521c080 type: LOAD response_requested: true event: 2751602
169187118:[cpu1_DTLB] try_hit instr_id: 48363681 address: 0x7fa76521c080 v_address: 0x7fa76521c080 data: 0x0 set: 12 way: 2 (HIT) type: LOAD cycle: 2751602
169187215:[cpu1_L1D] try_hit instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 data: 0x0 set: 2 way: 12 (MISS) type: LOAD cycle: 2751603
169187216:[cpu1_L1D] handle_miss instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 type: LOAD local_prefetch: false cycle: 2751603
169187217:[channel] do_add_queue instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 type: LOAD
169187379:[ROB] do_execution instr_id: 48363681 event_cycle: 2751606
169188876:[TAG] initiate_tag_check instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 type: LOAD response_requested: true event: 2751635
169189890:[cpu1_L2C] try_hit instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 data: 0x0 set: 1282 way: 16 (MISS) type: LOAD cycle: 2751655
169189891:[cpu1_L2C] handle_miss instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 type: LOAD local_prefetch: false cycle: 2751655
169189892:[channel] do_add_queue instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 type: LOAD FULL
169189942:[cpu1_L2C] try_hit instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 data: 0x0 set: 1282 way: 16 (MISS) type: LOAD cycle: 2751656
169189943:[cpu1_L2C] handle_miss instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 type: LOAD local_prefetch: false cycle: 2751656
169189944:[channel] do_add_queue instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 type: LOAD
169195954:[TAG] initiate_tag_check instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 type: LOAD response_requested: true event: 1433221
169195955:[LLC_0] try_hit instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 data: 0x0 set: 258 way: 15 (MISS) type: LOAD cycle: 1433221
169195956:[LLC_0] handle_miss instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 type: LOAD local_prefetch: false cycle: 1433221
169195957:[channel] do_add_queue instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 type: LOAD
169196028:[LLC_0_MSHR] finish_packet instr_id: 48363681 address: 0x2788574080 data: 0x0 type: LOAD to_finish: 1 event: 1433222 current: 1433222
169196029:[LLC_0] handle_fill instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 set: 258 way: 4 type: LOAD prefetch_metadata: 0 cycle_enqueued: 1433221 cycle: 1433222
169196046:[cpu1_L2C_MSHR] finish_packet instr_id: 48363681 address: 0x2788574080 data: 0x0 type: LOAD to_finish: 1 event: 2751787 current: 2751787
169196047:[cpu1_L2C] handle_fill instr_id: 48363681 address: 0x2788574080 v_address: 0x7fa76521c080 set: 1282 way: 0 type: LOAD prefetch_metadata: 0 cycle_enqueued: 2751656 cycle: 2751787
177759825:[cpu1_ROB] entry:   0 instr_id: 48363681 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 2751606
177760249:[cpu1_LQ] entry:  71 instr_id: 48363681 address: 0x7fa76521c080 fetch_issued: true event_cycle: 2751606 waits on -

mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "48363788" ./debug_sp.txt
169186185:[DISPATCH] do_memory_scheduling instr_id: 48363788 loads: 1 stores: 0
169186270:[LQ] execute_load instr_id: 48363788 vaddr: 0x7fa76521c0a0
169186271:[channel] do_add_queue instr_id: 48363788 address: 0x7fa76521c0a0 v_address: 0x7fa76521c0a0 type: LOAD
169187774:[ROB] do_execution instr_id: 48363788 event_cycle: 2751612
177759851:[cpu1_ROB] entry:  26 instr_id: 48363788 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 2751612
177760253:[cpu1_LQ] entry:  75 instr_id: 48363788 address: 0x7fa76521c0a0 fetch_issued: true event_cycle: 2751612 waits on -


mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "51970992" ./debug_sp.txt
177746852:[DISPATCH] do_memory_scheduling instr_id: 51970992 loads: 1 stores: 0
177746890:[LQ] execute_load instr_id: 51970992 vaddr: 0x7fa73bd1c5d8
177746891:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748008:[ROB] do_execution instr_id: 51970992 event_cycle: 2988892
177748484:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988912
177748485:[channel] do_add_queue instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177748486:[TRANSLATE] do_issue_translation instr_id: 51970992 paddr: 0x7fa73bd1c5d8 vaddr: 0x7fa73bd1c5d8 cycle: LOAD
177748511:[TAG] initiate_tag_check instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988913
177748512:[cpu0_DTLB] try_hit instr_id: 51970992 address: 0x7fa73bd1c5d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 12 way: 2 (HIT) type: LOAD cycle: 2988913
177748524:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988914
177748646:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988919
177748647:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988919
177748648:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD FULL
177748663:[cpu0_L1D] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 23 way: 12 (MISS) type: LOAD cycle: 2988920
177748664:[cpu0_L1D] handle_miss instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD local_prefetch: false cycle: 2988920
177748665:[channel] do_add_queue instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD
177749082:[TAG] initiate_tag_check instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 type: LOAD response_requested: true event: 2988953
177749083:[cpu0_L2C] try_hit instr_id: 51970992 address: 0x5cae7765d8 v_address: 0x7fa73bd1c5d8 data: 0x0 set: 1431 way: 2 (HIT) type: LOAD cycle: 2988953
177760641:[cpu0_ROB] entry:   0 instr_id: 51970992 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 2988892
177761101:[cpu0_LQ] entry: 107 instr_id: 51970992 address: 0x7fa73bd1c5d8 fetch_issued: true event_cycle: 2988892 waits on -

mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "waits on -" ./debug_sp.txt
@177755894:[cpu7_LQ] entry:   3 instr_id: 1438499 address: 0x7fa7dd173af0 fetch_issued: true event_cycle: 50864 waits on -
@177755902:[cpu7_LQ] entry:  11 instr_id: 1438710 address: 0x7fa7dd173ac0 fetch_issued: true event_cycle: 50873 waits on -
@177755904:[cpu7_LQ] entry:  13 instr_id: 1438356 address: 0x7fa7dd173af8 fetch_issued: true event_cycle: 50857 waits on -
177755906:[cpu7_LQ] entry:  15 instr_id: 1438353 address: 0x7fa7dd173ad0 fetch_issued: true event_cycle: 50856 waits on -
177755921:[cpu7_LQ] entry:  30 instr_id: 1437884 address: 0x7fa7dd173ac8 fetch_issued: true event_cycle: 50846 waits on -
177755922:[cpu7_LQ] entry:  31 instr_id: 1437885 address: 0x7fa7dd173ad0 fetch_issued: true event_cycle: 50846 waits on -
177755924:[cpu7_LQ] entry:  33 instr_id: 1437888 address: 0x7fa7dd173af0 fetch_issued: true event_cycle: 50847 waits on -
177755925:[cpu7_LQ] entry:  34 instr_id: 1438783 address: 0x7fa7dd173af8 fetch_issued: true event_cycle: 50876 waits on -
177755928:[cpu7_LQ] entry:  37 instr_id: 1438807 address: 0x7fa7dd173ad0 fetch_issued: true event_cycle: 50877 waits on -
177755934:[cpu7_LQ] entry:  43 instr_id: 1438298 address: 0x7fa7dd173ac0 fetch_issued: true event_cycle: 50853 waits on -
177755936:[cpu7_LQ] entry:  45 instr_id: 1438301 address: 0x7fa7dd173ae8 fetch_issued: true event_cycle: 50854 waits on -
177756633:[cpu2_LQ] entry:   1 instr_id: 7794718 address: 0x7fa5c94ef008 fetch_issued: true event_cycle: 314381 waits on -
177757366:[cpu3_LQ] entry:  32 instr_id: 4573832 address: 0x7fa7650fbd60 fetch_issued: true event_cycle: 178353 waits on -
177758169:[cpu6_LQ] entry: 101 instr_id: 1660282 address: 0x7fa7a3481c38 fetch_issued: true event_cycle: 58218 waits on -
177758863:[cpu4_LQ] entry:  86 instr_id: 19771865 address: 0x7fa512239570 fetch_issued: true event_cycle: 924004 waits on -
177759530:[cpu5_LQ] entry:  80 instr_id: 16496933 address: 0x7fa6fec482c0 fetch_issued: true event_cycle: 754614 waits on -
177760249:[cpu1_LQ] entry:  71 instr_id: 48363681 address: 0x7fa76521c080 fetch_issued: true event_cycle: 2751606 waits on -
177760253:[cpu1_LQ] entry:  75 instr_id: 48363788 address: 0x7fa76521c0a0 fetch_issued: true event_cycle: 2751612 waits on -
177761101:[cpu0_LQ] entry: 107 instr_id: 51970992 address: 0x7fa73bd1c5d8 fetch_issued: true event_cycle: 2988892 waits on -



70:./sp_pa_included_1B_test_translation_250311.txt:356608:[cpu7_ROB] entry:   0 instr_id: 1437884 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 50846
71:./sp_pa_included_1B_test_translation_250311.txt:356609:[cpu7_ROB] entry:   1 instr_id: 1437885 fetched: 2 scheduled: 2 executed: 1 num_reg_dependent: 0 num_mem_ops: 1 event: 50846


mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "1437884" ./debug_sp.txt
8753760:[DISPATCH] do_memory_scheduling instr_id: 1437884 loads: 1 stores: 0
8754698:[LQ] execute_load instr_id: 1437884 vaddr: 0x7fa7dd173ac8
8754699:[channel] do_add_queue instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 type: LOAD
8755216:[ROB] do_execution instr_id: 1437884 event_cycle: 50846
8757052:[TAG] initiate_tag_check instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 type: LOAD response_requested: true event: 50855
8757054:[channel] do_add_queue instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 type: LOAD
8757055:[TRANSLATE] do_issue_translation instr_id: 1437884 paddr: 0x7fa7dd173ac8 vaddr: 0x7fa7dd173ac8 cycle: LOAD
8757129:[TAG] initiate_tag_check instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 type: LOAD response_requested: true event: 50856
8757131:[cpu7_DTLB] try_hit instr_id: 1437884 address: 0x7fa7dd173ac8 v_address: 0x7fa7dd173ac8 data: 0x0 set: 3 way: 2 (HIT) type: LOAD cycle: 50856
8757182:[cpu7_L1D] try_hit instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 data: 0x0 set: 43 way: 12 (MISS) type: LOAD cycle: 50856
8757183:[cpu7_L1D] handle_miss instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD local_prefetch: false cycle: 50856
8757184:[channel] do_add_queue instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD
8757570:[TAG] initiate_tag_check instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD response_requested: true event: 50858
8757571:[cpu7_L2C] try_hit instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 data: 0x0 set: 491 way: 16 (MISS) type: LOAD cycle: 50858
8757572:[cpu7_L2C] handle_miss instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD local_prefetch: false cycle: 50858
8757573:[channel] do_add_queue instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD
8794127:[TAG] initiate_tag_check instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 type: LOAD response_requested: true event: 26595
8794128:[LLC_3] try_hit instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 data: 0x0 set: 491 way: 13 (HIT) type: LOAD cycle: 26595
8794270:[cpu7_L2C_MSHR] finish_packet instr_id: 1437884 address: 0x4adda27ac8 data: 0x0 type: LOAD to_finish: 1 event: 51063 current: 51063
8794271:[cpu7_L2C] handle_fill instr_id: 1437884 address: 0x4adda27ac8 v_address: 0x7fa7dd173ac8 set: 491 way: 2 type: LOAD prefetch_metadata: 0 cycle_enqueued: 50858 cycle: 51063
^C
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "1437885" ./debug_sp.txt
8753761:[DISPATCH] do_memory_scheduling instr_id: 1437885 loads: 1 stores: 0
8755001:[LQ] execute_load instr_id: 1437885 vaddr: 0x7fa7dd173ad0
8755002:[channel] do_add_queue instr_id: 1437885 address: 0x7fa7dd173ad0 v_address: 0x7fa7dd173ad0 type: LOAD
8755217:[ROB] do_execution instr_id: 1437885 event_cycle: 50846



mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "waits on -" ./debug_sp_2.txt
177755894:[cpu7_LQ] entry:   3 instr_id: 1438499 address: 0x7fa7dd173af0 fetch_issued: true event_cycle: 50864 waits on -
177755902:[cpu7_LQ] entry:  11 instr_id: 1438710 address: 0x7fa7dd173ac0 fetch_issued: true event_cycle: 50873 waits on -
177755904:[cpu7_LQ] entry:  13 instr_id: 1438356 address: 0x7fa7dd173af8 fetch_issued: true event_cycle: 50857 waits on -
177755906:[cpu7_LQ] entry:  15 instr_id: 1438353 address: 0x7fa7dd173ad0 fetch_issued: true event_cycle: 50856 waits on -
177755921:[cpu7_LQ] entry:  30 instr_id: 1437884 address: 0x7fa7dd173ac8 fetch_issued: true event_cycle: 50846 waits on -
177755922:[cpu7_LQ] entry:  31 instr_id: 1437885 address: 0x7fa7dd173ad0 fetch_issued: true event_cycle: 50846 waits on -
177755924:[cpu7_LQ] entry:  33 instr_id: 1437888 address: 0x7fa7dd173af0 fetch_issued: true event_cycle: 50847 waits on -
177755925:[cpu7_LQ] entry:  34 instr_id: 1438783 address: 0x7fa7dd173af8 fetch_issued: true event_cycle: 50876 waits on -
177755928:[cpu7_LQ] entry:  37 instr_id: 1438807 address: 0x7fa7dd173ad0 fetch_issued: true event_cycle: 50877 waits on -
177755934:[cpu7_LQ] entry:  43 instr_id: 1438298 address: 0x7fa7dd173ac0 fetch_issued: true event_cycle: 50853 waits on -
177755936:[cpu7_LQ] entry:  45 instr_id: 1438301 address: 0x7fa7dd173ae8 fetch_issued: true event_cycle: 50854 waits on -
177756633:[cpu2_LQ] entry:   1 instr_id: 7794718 address: 0x7fa5c94ef008 fetch_issued: true event_cycle: 314381 waits on -
177757366:[cpu3_LQ] entry:  32 instr_id: 4573832 address: 0x7fa7650fbd60 fetch_issued: true event_cycle: 178353 waits on -
177758169:[cpu6_LQ] entry: 101 instr_id: 1660282 address: 0x7fa7a3481c38 fetch_issued: true event_cycle: 58218 waits on -
177758863:[cpu4_LQ] entry:  86 instr_id: 19771865 address: 0x7fa512239570 fetch_issued: true event_cycle: 924004 waits on -
177759530:[cpu5_LQ] entry:  80 instr_id: 16496933 address: 0x7fa6fec482c0 fetch_issued: true event_cycle: 754614 waits on -
177760249:[cpu1_LQ] entry:  71 instr_id: 48363681 address: 0x7fa76521c080 fetch_issued: true event_cycle: 2751606 waits on -
177760253:[cpu1_LQ] entry:  75 instr_id: 48363788 address: 0x7fa76521c0a0 fetch_issued: true event_cycle: 2751612 waits on -
177761101:[cpu0_LQ] entry: 107 instr_id: 51970992 address: 0x7fa73bd1c5d8 fetch_issued: true event_cycle: 2988892 waits on -
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "0x7fa7dd173af0" ./debug_sp_2.txt
8755507:[LQ] execute_load instr_id: 1437888 vaddr: 0x7fa7dd173af0
8755508:[channel] do_add_queue instr_id: 1437888 address: 0x7fa7dd173af0 v_address: 0x7fa7dd173af0 type: LOAD
8756428:[LQ] execute_load instr_id: 1438499 vaddr: 0x7fa7dd173af0
8756429:[channel] do_add_queue instr_id: 1438499 address: 0x7fa7dd173af0 v_address: 0x7fa7dd173af0 type: LOAD
^C
mw@chicken:~/minjae/ChampSim/test_log$ grep -rni "1438499" ./debug_sp_2.txt
8756136:[DISPATCH] do_memory_scheduling instr_id: 1438499 loads: 1 stores: 0
8756428:[LQ] execute_load instr_id: 1438499 vaddr: 0x7fa7dd173af0
8756429:[channel] do_add_queue instr_id: 1438499 address: 0x7fa7dd173af0 v_address: 0x7fa7dd173af0 type: LOAD
8758801:[ROB] do_execution instr_id: 1438499 event_cycle: 50864


