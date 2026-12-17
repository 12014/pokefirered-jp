#include "easy_chat.h"
#include "constants/easy_chat.h"

// Revision 1 groups identical Japanese spellings and displays the first unlocked word.
#if REVISION == 0
#define EC_DUPLICATE(first, second) first
#else
#define EC_DUPLICATE(first, second) EC_WORD_UNDEFINED, 2, first, second
#endif

static const u16 sEasyChatWordsByLetter_Index00[] = {
    3072, 3073, 3074, 3075, 3076, 3077, 3078, 3079,
    3080, 9301
};
static const u16 sEasyChatWordsByLetter_Index01[] = {
    7680, 3081, 10775, 10776,  391, 3082, 9447, 1536,
    9517, 4608, 2560, 6656, 5632,  531, 7168, 5633,
    1024, 1025, 9497, 9358, 9387,  292, 5634, 7169,
     356, 9450, 7170, EC_DUPLICATE(10871, 119), 5635, 5636, 4609, 5637,
    2561,  280, 5120, 1026, 5121, 7681, 5638, 9449,
    2562, 2563, 2564, 2565, 2566, 2567, 9307, 6657,
    7682, 3584,  390, 3083, 9253,  376, 9446, 9420,
    9456, 5122, 1027,  311, 1028,  312, 9325, 3084,
    9474, 5123, 10920, 2048, 10911, 1029, 7683, 5124,
    5639, 5640, 6144, 7684, 7685, 9528, 9361, 4610,
    9443, 7686, 10953, 3585
};
static const u16 sEasyChatWordsByLetter_Index02[] = {
    9231, 5125, 10885, 5641, 3085, 2049, 5126, 1030,
    9315, 9378, 5127, 4611, 5642, 2050, 2051, 2052,
    1537, 5128, 1031, EC_DUPLICATE(10826, 74), 5129, 3586, 5130, 4096,
    9436, 7171, 7172, 1538, 9475, 7173, 5131, 5643,
    5132, 7174, 10919, 9297, 5133, 10973, 9423, 9389,
    8705, 7175, 5134, 2053, 9431, 9319, 2054, 5135,
     387, 1032, 1033, 1034, 10847, 9304, 9465, 9373
};
static const u16 sEasyChatWordsByLetter_Index03[] = {
    10811, 3086, 3087, 7687, 9527, 3088, 3089, 4612,
    9466, 3587, 10937, 9529, 6658, 9263, 6145, 1035,
    1036, 10822, 10823, 10946, 3090, 3091, 3092, 5136,
    5137, 3588, 9396, 10972, 5138, 4613, 4614, 8192,
    3093, 3094
};
static const u16 sEasyChatWordsByLetter_Index04[] = {
    EC_DUPLICATE(10979, 227), 9530, 1037, 9393, 7176, 6659, 10942, 3095,
    3096, 10948, 3097, 4615, 1038,  315,  316, 10859,
    3098, 4616, 10991, 10877, 10996, 9324
};
static const u16 sEasyChatWordsByLetter_Index05[] = {
    3099, 9444, 9219, 9335, 3100, 3101, 2055, 5139,
     305, 10912, 10914, 9531, 9278, 2568, 6660, 4617,
    6146, 5644, 9478, 7688, 10976, 9406, 5140, 6147,
    5645, 10809, 5646, 5141, 2569, 5647, 5648, 2570,
    6661, 3589, 10913, 9476, 4618, 2056, 3102, 2571,
    2572, 10986, 7177, 2573, 5142, 9526, 2574,  347,
    10773, 10774, 9477, 2575, 5649, 2576, 3590, 2577,
    6148, 5650, 6662, 10891, 10890, 2057, 5143, 5144,
    6663, 2578, 2579, 4097, 8706, 2580, 7178, 9432,
    6664, 2581, 9504
};
static const u16 sEasyChatWordsByLetter_Index06[] = {
    4098, 10810, 6665, 2582, 3103, 4099,  404, 6666,
    9286, EC_DUPLICATE(10820, 68), 1039, 10901, EC_DUPLICATE(10879, 127), 6149, 9284, 4619,
    5651, 9388, 9269, 9532, 1539, 1040, 9375,  317,
    1041, 9320,  377, 1042, 1043, 4100, 9232, 1044,
    2583, 8193, 9322, 1540, 5652, 1541, 8194, 1542,
    8195, 4620, 4621, 1045, 6150, 1046, 1543, 1544,
    1545, 1546, 1547, 4101, 4622, 9266, 3591, 1548,
    2584, 10895, 10892, 1047, 10893, 10989, 9229, EC_DUPLICATE(5653, 9333),
    9458, 9260, 9303, 9225, 9499, 10760, 10761, 6667,
    4102, 10835, 7179, 3592, 10856, 10857, 9479,  291,
    9218, 9344, 9326, 9348, 10867, 2585, 1048, 5654,
    1049, 9496, 6668, 1050, 9533, 6669, 4623, 4624,
    5145
};
static const u16 sEasyChatWordsByLetter_Index07[] = {
    1549, 9332, 9480, 5655, 4625, 4626, 9418, 4627,
    5656, 9395, 5657, 9481, 4628, 6151, 7180,  307,
     306, 9363, 4629, 8707,  330, 3593, 10944, 2586,
    2587, 2588,  512, 2589, 2590, 2591, 5658, 1550,
     277, 3104, 3105, 10762,  309, EC_DUPLICATE(10882, 130), 10830, 8196,
    9357, EC_DUPLICATE(10790, 38), 1051, 7181, 2592, 4630, 9379, 1551,
    EC_DUPLICATE(10955, 203),  393, EC_DUPLICATE(10934, 182), 9534, EC_DUPLICATE(10982, 230), 10851, 9535, 7182
};
static const u16 sEasyChatWordsByLetter_Index08[] = {
    1052, EC_DUPLICATE(10796, 44), 9536, 8197, 9537, 6152, 2058,  355,
    10956, 3106, 9385, 4631, 4632,  405, 10959, 1552,
     287, 8726, 10850, 9368, 10962, 1053,  532, 5659,
    6153, 8198, 8199, 6670, 4103, 9330, 9428, 9454,
    EC_DUPLICATE(10921, 169), 2593
};
static const u16 sEasyChatWordsByLetter_Index09[] = {
    EC_DUPLICATE(10815, 63), 6671, 1054, 9416, 9283, 3107,  366, 5146,
     513, 7183, 3594,  290, 10846, 5147, 9462, 10880
};
static const u16 sEasyChatWordsByLetter_Index10[] = {
    1553, EC_DUPLICATE(10881, 129), EC_DUPLICATE(10833, 81), 7689,  514, 1554, 9451, 1555,
    9313, 9445, 10844, EC_DUPLICATE(1055, 10845),  321, 1056, EC_DUPLICATE(10819, 67), 10766,
    8200,  367, 9412,  382, 9386, 4104, 9538, 3595,
    EC_DUPLICATE(10806, 54), 6672, 7690, 9359, 3596, 6154, 2594,  383,
    5660, 9397,  370, 7691, 7184,  299, 7185, 9482,
    EC_DUPLICATE(10983, 231), 9525, 2059, 2060, 2061,  396, 9419, 2062,
    10771, 7692, EC_DUPLICATE(10807, 55), EC_DUPLICATE(10794, 42), 7693, 6673, 7694, 7695,
    EC_DUPLICATE(10828, 76), EC_DUPLICATE(10827, 75), 9421, 8201, 4633, 9400, EC_DUPLICATE(1057, 1556), 8708,
    7186, 7696, 2063, 10800, 6155, 6674
};
static const u16 sEasyChatWordsByLetter_Index11[] = {
    3597, 3598,  394, 6156, 9276, 5148, 9365, 9310,
    9570, EC_DUPLICATE(10864, 112), 1557, EC_DUPLICATE(10863, 111), 9311, 5149, 5661, 1558,
     375, 5662, 6675, 3599, 3600, 10999, EC_DUPLICATE(10974, 222), 1559,
     515,  344, 2595,  362, 4634, 5150, 1058,  331,
    2064, 8202, 5663, 9469, 10858, 5151, 2596, 2065,
     380, 2066, 10897, 10887, EC_DUPLICATE(10779, 27), EC_DUPLICATE(10780, 28), 4635, 6676
};
static const u16 sEasyChatWordsByLetter_Index12[] = {
    4636, EC_DUPLICATE(10869, 117),  381, 1059, 10842, 9539, 5152, 4105,
    7187,  288, 8203, 9540, 9460, 9282, 9321, 6157,
     327, 9305, 6158, 1060, 9483, 7697, 4637, 4638,
    9338, 9391, 2067, 5664, 9255, 2068, 5665, 6677,
    5666, 9336, 9294, 2597, 2598, 2599, 2600, 2601,
    2602, 5667, 4106, 4639, 5668, 9236, 1061, 1062,
    4107, 2069, 9541, 9463, 10886, 4108, 9484, 1063,
    3601, 7188,  279, 6159, 6160, 6161, 10839,  278,
     378, 6678, 4109, 1560, 6162, 1561, 4640,  409,
    5669, 1064, 5670, 9270, 1065, 9306,  516, 1066,
    5671, 4641, 9461, 9542, 9435, 1067
};
static const u16 sEasyChatWordsByLetter_Index13[] = {
    10997, 1068, 9287, 7189, 8711, 9543,  517, 4642,
    9501, 7190, 9382, 5153, 3602, 3603, 5154, 7191,
    EC_DUPLICATE(10873, 121), 9245, 7192, 8712, 5155, 9254, 7193, 10875,
    9417, 1069, 1070, 9244, 9544, 9425, EC_DUPLICATE(10793, 41),  304,
    10767, 9345, 9350, 6679, 2070, 9339, 10849, 10848,
    5672, 1071
};
static const u16 sEasyChatWordsByLetter_Index14[] = {
    4110,  518, 6163, 1072, 9290, 1073, 9437, 3604,
    9545, 10759, 1562, 11003, 1563, 6164, 8204,  519
};
static const u16 sEasyChatWordsByLetter_Index15[] = {
    4111, 7698,  360, EC_DUPLICATE(10954, 202), 9292, 7699, 9265, 7700,
    7194, 6680, 9235, 7701,  349, 7702, 2071, 7703,
    3605, 7704, 6681, 7705
};
static const u16 sEasyChatWordsByLetter_Index16[] = {
    4112, 4113,  300, 9761, 6682, 6165, 4643, 4644,
    4645, 5156, 4646, 4647, 4648, 1564, 9881, 10019,
    1074, 4649, 9854, 8727, 5157, 4114, 6683, 9855,
    10803, 1075, 1076, 10058, 9982, 3606, 4115, 1565,
    9749, 5158, 4116, EC_DUPLICATE(10868, 116), 3607, 1077,  395, 9967,
    4117,  298, 10059, 4650, 4651, 6684, 9769, 3608,
    4652, 5673,  520, 9863, 9849,  341, 9913, 10854,
    9868, 5159, 8205, 4118, 4119, 3609, 8206, 4653,
    2603, 2604, 2605, 2606, 2607, 2608, 2609, 4120,
    8728, 6685,  398
};
static const u16 sEasyChatWordsByLetter_Index17[] = {
    5160, 9835, 3108, 5161, 1566, 1078, 9797, 4654,
    1079, 10904,  357, 1567, 2610, 6686, 9776, 9997,
    3610, 1080, 3611, EC_DUPLICATE(10922, 170),  411,  359,  358
};
static const u16 sEasyChatWordsByLetter_Index18[] = {
    7195,  521, 5674, 5675, 5676, 5162, 7196, 9964,
    6687, 4121, 3612,  301, 9792, 10020, 3613, 3614,
    4122, 9758, 9760, 9745, 4123, 10060, 10965, 4124,
    1568, 1569, 4655, 4656, 10061, 6688, 9742, 9750
};
static const u16 sEasyChatWordsByLetter_Index19[] = {
    10802, 4125, 4126, 4127, 6689,  410, 1570, 6166,
    1571, 6167, 5677, 5678, 9888, 9904, 6690, 4128,
    6168, 4129, 4130, 4131, 4132, 6169, 4133, 4134,
    9998,  302, 10062, 10975, 5679, 6170, 3109, 7706,
    3615, 10977, 5680, 10980, 6171, 9828, 1081, 9812,
    1082, 10079, 9826, 1572, 9914, 9814, 9920, 6691,
    1573, 8713, 1083, 10933, 6172
};
static const u16 sEasyChatWordsByLetter_Index20[] = {
    7707, 6173, 3616, 4657, 3617, 2072, 4135, 2073,
    4136, 10063, EC_DUPLICATE(10836, 84), EC_DUPLICATE(10837, 85), 10987, 10064, EC_DUPLICATE(10861, 109), 4137,
    7197, 8207, 1084, 5163, 9867, EC_DUPLICATE(10825, 73),  294,  522,
    9820, 10033, 9805, 1085, 9768, 9859, 10928, 10927,
    9879,  371, EC_DUPLICATE(10870, 118),  323, 9764, 7708, 5164,  342,
     343, 7709, 9754, 10068, 9864, 5165, 2611, 7198,
    9889, 1086, 10065, 10763, 3618, 9999, 9895, 7710,
    9793, 7711, 1087,  523, 7712, 10028, 9917,  369,
    9896, 9861, 1088, 5166, 8208, 7713, EC_DUPLICATE(10984, 232),  339
};
static const u16 sEasyChatWordsByLetter_Index21[] = {
    2074, 5167, 4658, 9829, 5168, 2612, 9773, 5681,
    4138, 5169, EC_DUPLICATE(10795, 43), 7199,  332, 10855, 5170, 8209,
    7714, 4139, 4140, 4141, 4142, 6174, 1089, 10031,
     364,  324, 9785, 5682, 10000, 3619, 7715, 2075,
    7716, 4143, 3620, 7717, 4144, 4145, 3621, 3622,
    3623, 7718, 7719
};
static const u16 sEasyChatWordsByLetter_Index22[] = {
    10030, 1574, 1090, 7200, 10786, 10783, 9752, 10781,
    10784, 10782, 10785, 3624, 9969, 3625, 10804, 6175,
    10967, 10813, 10938, 10814, 10812, 9771, 6176
};
static const u16 sEasyChatWordsByLetter_Index23[] = {
    6692, 10947,  303,  284, 5171, 8210
};
static const u16 sEasyChatWordsByLetter_Index24[] = {
    4146, EC_DUPLICATE(10929, 177), EC_DUPLICATE(10930, 178), 2076, 4147, 10001, 9980, 9942,
    9734, 10002, 9985, 9807, 9884, 1575, 5683, 5684,
    10003, 1091,  319, 9821
};
static const u16 sEasyChatWordsByLetter_Index25[] = {
    4148, 4149, 2077, 1092, EC_DUPLICATE(1093, 8714), 5685,  345, 10958,
    9762,  320, 9984, 4659, 5686, 9902
};
static const u16 sEasyChatWordsByLetter_Index26[] = {
    3110, 2078,  524, 6177, 10066, 8211,  373, 3111,
    10036, 9784, 8715, 10032, 2079, 2080, 10838, 9791,
    10004, 1094, 10960, 9939, 9983, 8212,  340,  372,
    8213, 10909, 10900, 9951, 9740, 9739, 7201, 2081,
     282, 5687, 5688,  296,  295, 6693, 10010, 9729,
    10764, 5689, 5690, 4150,  533, 1095, 10964,  308,
    3626, 9803, 3112, 1576, 9954, 6694, 5691, 5692,
    9808, 10939,  351, 9878, 10994,  379, 9789, 5693,
    10081, 5172, 1096, 10798, 10799, 9915, 8214, 9840,
    10963, 1097,  336, 8215, 10874, 7202, 10988, 10843,
     386, 11000,  374
};
static const u16 sEasyChatWordsByLetter_Index27[] = {
    10925, 3113, 10765, 6695, EC_DUPLICATE(10777, 25), 9841, 1098, 5173,
    10788, 1099, 10770, 10769, 7720, EC_DUPLICATE(10924, 172), 9738, 4660,
    9886, 10787, 1100, 8719, 2613, 5174, 10756, EC_DUPLICATE(10872, 120),
    5175, 10907, 9780,  333, 5176, 10943, 5177, 10018,
    10968, 3114, 9874, 1101, EC_DUPLICATE(10852, 100), 7203, 10067, 6696,
    6697,  328
};
static const u16 sEasyChatWordsByLetter_Index28[] = {
     534, 1577, 10898, 6698, 4661, 10014, 10888, EC_DUPLICATE(10817, 65),
    10878,  352, 10025, 10957, 9746, 1102, EC_DUPLICATE(10792, 40), 9979,
    5178, 10754, 10753, 1103, 1104, 10755, 5179, 1578,
    5694, 3115, 10894, 8216, 10992, 3116, 9787, EC_DUPLICATE(10926, 174),
    3117, 9751, 1105, 7204, 1106,  334, 1107, 10035,
     353, 10949, 9876, 8217, 10026, 5695, 10896, EC_DUPLICATE(10791, 39),
    10961, 8218, 10034, 10027, 9945, 1108, 3118, 10012
};
static const u16 sEasyChatWordsByLetter_Index29[] = {
    2082,  326, 10905, 5180, 5181, 3119, EC_DUPLICATE(10840, 88), EC_DUPLICATE(10841, 89),
    1109, 9852, 9916, 9865, 3120, EC_DUPLICATE(10966, 214),  310, 10981,
    10805, 8219, 10860, 6178, 1110, 9872
};
static const u16 sEasyChatWordsByLetter_Index30[] = {
    10070, 1579, 11002, 1111, 6699, 1112, 9774,  314,
     313, 2614, 6700, 10915,  397, 6701, 9926, 2615,
    2616, 2617, 2618, 2619, 2620,  526,  527,  528,
    1113, 10021, 4662, 10071,  384, 10022,  286, 10768,
    3627, 10829, 9853, 9883, 1114, 9811, 1115, 9735,
    10940, 3121, 5696, 3122, 10889, 10985, 10072, 9923,
    8220,  385, 6702, 1580, 3628
};
static const u16 sEasyChatWordsByLetter_Index31[] = {
    3123, 4151, 1581, 1116,  354, 7205, 1117, 9763,
    9919, EC_DUPLICATE(10971, 219), 9950,  335, EC_DUPLICATE(10970, 218), 1118, 10908, 5697,
    1582, 1583, 1584, 1585, 3629, 3630, 10073, 10005,
    6179, 4152, 8723, 8221, 4153, 4154, 10821, EC_DUPLICATE(10862, 110),
    2083, 8222, 5182,  289, 3631, 10069, 9911, 6703,
    3632, 4663, 1586, 9910,  293, EC_DUPLICATE(10935, 183), EC_DUPLICATE(10936, 184), 9839,
    3633,  368, EC_DUPLICATE(10853, 101), 9755, 6704, 10808, 4664, 10978
};
static const u16 sEasyChatWordsByLetter_Index32[] = {
    1587, 9892, 7721, 9925, 9770, 1119, 10074,  283,
    9783, 10024, 10080, 1120, 5698, 4665, 4155, 9759,
    9882, 9922, 5699, 1588, 1589,  535, 10899, 9934,
    9921, 10903, 10902, 9971, 9976, 5700, 9936, 10993,
     329, 2621, 2622, 2623, 2624, 2625
};
static const u16 sEasyChatWordsByLetter_Index33[] = {
    3634, 10952, 7206, 3124, 1121, 1122, 3635, 10990,
    1590, 3125, 3126
};
static const u16 sEasyChatWordsByLetter_Index34[] = {
    10075, 6180, 9800, 9753, 9733, 10906, 9952, 5701,
    9965, 4666,  400, 10884, 9960,  399, 8223, 6181,
    3636, EC_DUPLICATE(10824, 72), 8224, 10931, 9941, 1123, 1124
};
static const u16 sEasyChatWordsByLetter_Index35[] = {
    7207, 1125, 7208, 3637, 7209, 10932, 2084, 5702,
    3638, 4156, 1126, 9830, 3639, 1127, 1128, 1591,
    10801, 4157, 10866
};
static const u16 sEasyChatWordsByLetter_Index36[] = {
    2085, 6182, 5183,  318, 6705, 4667, 9946, 4668,
    3640, 3641, 2086, 10951, 10832, 9801, 10831, 4669,
    10950,  322, 4670, 4671, 1129,  365, 10945
};
static const u16 sEasyChatWordsByLetter_Index37[] = {
     346, 5703, 8729, 9846, 6183, 9866, 5704, 5705,
     389, EC_DUPLICATE(10816, 64)
};
static const u16 sEasyChatWordsByLetter_Index38[] = {
    4158, 2087, 9779, 2088, 6184, 1130, 4159, 10998,
    3127, 4160, 4672, 9824, 1131, 5184, 10017, 3128,
    6706, 7210, 4161,  361, 1592, 3642, 7211, 10916,
    2089, 1593, 1594, 5185
};
static const u16 sEasyChatWordsByLetter_Index39[] = {
    10995, 7212, EC_DUPLICATE(10778, 26), 2626, 6185,  338, 5186, 1595,
     285,  337, 5187, 6186, 10023, 10865, 10772,  407,
     408,  325, 10883, 8225, EC_DUPLICATE(10797, 45), 3129,  392, 5706,
    5707, 8724, EC_DUPLICATE(10923, 171)
};
static const u16 sEasyChatWordsByLetter_Index40[] = {
    1596,  536, 10076, 10757, 10758, 10006, 9843, 10015,
    10007, 8725, 6707, 9810, 9953, 10077, 6708,  388,
    10969, 1132
};
static const u16 sEasyChatWordsByLetter_Index41[] = {
    10876, 8730, 1597, 11001, 6709,  348,  529, 4162,
     350,  297, 8226
};
static const u16 sEasyChatWordsByLetter_Index42[] = {
    EC_DUPLICATE(10834, 82), 9736, 9786,  402,  403,  401,  406,  537,
    10918, 10917, 3643,  530, 9938, 9732, 6187
};
static const u16 sEasyChatWordsByLetter_Index43[] = {
    9858, EC_DUPLICATE(10789, 37),  363, 9927, 10078, 4673, 4674
};
static const u16 sEasyChatWordsByLetter_Index44[] = {
    3130, 6188, 3131, 8731, 3132,  281, 4675, 4676,
    5708, 8227, 4163, 1598, 2627, 5709, 2628, 2629,
    2630, 2631, 2632, 2633, 2634, 10941, 9906, 3133,
    10910, 3134, 4164, 9893, 5188, EC_DUPLICATE(10818, 66)
};

#undef EC_DUPLICATE

static const struct EasyChatWordsByLetter sEasyChatWordsByLetterPointers[] = {
    {sEasyChatWordsByLetter_Index00, 10},
    {sEasyChatWordsByLetter_Index01, ARRAY_COUNT(sEasyChatWordsByLetter_Index01)},
    {sEasyChatWordsByLetter_Index02, ARRAY_COUNT(sEasyChatWordsByLetter_Index02)},
    {sEasyChatWordsByLetter_Index03, 34},
    {sEasyChatWordsByLetter_Index04, ARRAY_COUNT(sEasyChatWordsByLetter_Index04)},
    {sEasyChatWordsByLetter_Index05, 75},
    {sEasyChatWordsByLetter_Index06, ARRAY_COUNT(sEasyChatWordsByLetter_Index06)},
    {sEasyChatWordsByLetter_Index07, ARRAY_COUNT(sEasyChatWordsByLetter_Index07)},
    {sEasyChatWordsByLetter_Index08, ARRAY_COUNT(sEasyChatWordsByLetter_Index08)},
    {sEasyChatWordsByLetter_Index09, ARRAY_COUNT(sEasyChatWordsByLetter_Index09)},
    {sEasyChatWordsByLetter_Index10, ARRAY_COUNT(sEasyChatWordsByLetter_Index10)},
    {sEasyChatWordsByLetter_Index11, ARRAY_COUNT(sEasyChatWordsByLetter_Index11)},
    {sEasyChatWordsByLetter_Index12, ARRAY_COUNT(sEasyChatWordsByLetter_Index12)},
    {sEasyChatWordsByLetter_Index13, ARRAY_COUNT(sEasyChatWordsByLetter_Index13)},
    {sEasyChatWordsByLetter_Index14, 16},
    {sEasyChatWordsByLetter_Index15, ARRAY_COUNT(sEasyChatWordsByLetter_Index15)},
    {sEasyChatWordsByLetter_Index16, ARRAY_COUNT(sEasyChatWordsByLetter_Index16)},
    {sEasyChatWordsByLetter_Index17, ARRAY_COUNT(sEasyChatWordsByLetter_Index17)},
    {sEasyChatWordsByLetter_Index18, 32},
    {sEasyChatWordsByLetter_Index19, 53},
    {sEasyChatWordsByLetter_Index20, ARRAY_COUNT(sEasyChatWordsByLetter_Index20)},
    {sEasyChatWordsByLetter_Index21, ARRAY_COUNT(sEasyChatWordsByLetter_Index21)},
    {sEasyChatWordsByLetter_Index22, 23},
    {sEasyChatWordsByLetter_Index23, 6},
    {sEasyChatWordsByLetter_Index24, ARRAY_COUNT(sEasyChatWordsByLetter_Index24)},
    {sEasyChatWordsByLetter_Index25, ARRAY_COUNT(sEasyChatWordsByLetter_Index25)},
    {sEasyChatWordsByLetter_Index26, 83},
    {sEasyChatWordsByLetter_Index27, ARRAY_COUNT(sEasyChatWordsByLetter_Index27)},
    {sEasyChatWordsByLetter_Index28, ARRAY_COUNT(sEasyChatWordsByLetter_Index28)},
    {sEasyChatWordsByLetter_Index29, ARRAY_COUNT(sEasyChatWordsByLetter_Index29)},
    {sEasyChatWordsByLetter_Index30, 53},
    {sEasyChatWordsByLetter_Index31, ARRAY_COUNT(sEasyChatWordsByLetter_Index31)},
    {sEasyChatWordsByLetter_Index32, 38},
    {sEasyChatWordsByLetter_Index33, 11},
    {sEasyChatWordsByLetter_Index34, ARRAY_COUNT(sEasyChatWordsByLetter_Index34)},
    {sEasyChatWordsByLetter_Index35, 19},
    {sEasyChatWordsByLetter_Index36, 23},
    {sEasyChatWordsByLetter_Index37, ARRAY_COUNT(sEasyChatWordsByLetter_Index37)},
    {sEasyChatWordsByLetter_Index38, 28},
    {sEasyChatWordsByLetter_Index39, ARRAY_COUNT(sEasyChatWordsByLetter_Index39)},
    {sEasyChatWordsByLetter_Index40, 18},
    {sEasyChatWordsByLetter_Index41, 11},
    {sEasyChatWordsByLetter_Index42, ARRAY_COUNT(sEasyChatWordsByLetter_Index42)},
    {sEasyChatWordsByLetter_Index43, ARRAY_COUNT(sEasyChatWordsByLetter_Index43)},
    {sEasyChatWordsByLetter_Index44, ARRAY_COUNT(sEasyChatWordsByLetter_Index44)}
};
