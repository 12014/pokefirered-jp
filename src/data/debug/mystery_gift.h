const struct WonderCard gDebugCard_StampRally =
{
    .flagId = 5,
    .iconSpecies = SPECIES_PIKACHU,
    .idNumber = 333,
    .type = CARD_TYPE_STAMP,
    .bgType = 4,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 7,
    .titleText = __("ゲーフリない スタンプラリー カード"),
    .subtitleText = _("もらった ばんごう"),
    .bodyText =
    {
        __("ゲーフリの なかだけの"),
        __("スタンプラリー だ！"),
        __("7つのスタンプを あつめて"),
        __("すごい タマゴを もらおう！"),
    },
    .footerLine1Text = _("あつめた ポケモン スタンプ"),
    .footerLine2Text = {0},
};

const struct WonderCard gDebugCard_SurfPichu =
{
    .flagId = 4,
    .iconSpecies = SPECIES_PICHU,
    .idNumber = 4649,
    .type = CARD_TYPE_GIFT,
    .bgType = 3,
    .sendType = SEND_TYPE_ALLOWED,
    .maxStamps = 0,
    .titleText = _("タマゴ はいふ カード"),
    .subtitleText = _("もらった ばんごう"),
    .bodyText =
    {
        __("ポケセン 2かいで タマゴを もらおう！"),
        __("このカードは ともだちに くばる ことが"),
        __("できるぞ！ もらった カードでは くばる"),
        __("ことが できないので ちゅうい しよう"),
    },
    .footerLine1Text = __("カードを すてて しまうと タマゴを"),
    .footerLine2Text = __("もらえなく なってしまうぞ！"),
};

const struct WonderCard gDebugCard_VisitingTrainer =
{
    .flagId = 6,
    .iconSpecies = SPECIES_MEWTWO,
    .idNumber = 5505,
    .type = CARD_TYPE_GIFT,
    .bgType = 3,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 0,
    .titleText = _("ナナシマ トレーナー カード"),
    .subtitleText = _("もらった ばんごう"),
    .bodyText =
    {
        __("フレンドリー ショップの アンケートに"),
        __("あいことばを いれて ジョイスポットに"),
        __("カードを よみこませると ナナシマに"),
        __("いろいろな トレーナーを よべるぞ！"),
    },
    .footerLine1Text = __("あいことばを かえて ナナシマに"),
    .footerLine2Text = __("よぶ トレーナーを かえてみよう！"),
};

const struct WonderCard gDebugCard_BattleCount =
{
    .flagId = 7,
    .iconSpecies = SPECIES_SLOWBRO,
    .idNumber = 394,
    .type = CARD_TYPE_LINK_STAT,
    .bgType = 7,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 0,
    .titleText = _("たいせん カウント カード"),
    .subtitleText = _("もらった ばんごう"),
    .bodyText =
    {
        __("おなじ カードを もっている"),
        __("トレーナーと たいせん しよう！"),
        __("せいせきが カードに かきこまれるぞ"),
        __("ニュースで ランキングも みれるぞ"),
    },
    .footerLine1Text = _("つうしん せいせき"),
    .footerLine2Text = __("かち{DYNAMIC}{0x00}{0x08}まけ{DYNAMIC}{0x01}{0x08}こうかん{DYNAMIC}{0x02}{0x08}"),
};

const struct WonderCard gDebugCard_Debug =
{
    .flagId = 1,
    .iconSpecies = SPECIES_BULBASAUR,
    .idNumber = 9999,
    .type = CARD_TYPE_GIFT,
    .bgType = 0,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .maxStamps = 0,
    .titleText = _("ゲーフリ デバッグカード"),
    .subtitleText = _("もらった ばんごう"),
    .bodyText =
    {
        __("01234567890123456789"),
        __("01234567890123456789"),
        __("01234567890123456789"),
        __("01234567890123456789"),
    },
    .footerLine1Text = __("Aボタンで ともだちに カードを"),
    .footerLine2Text = _("くばります"),
};

const struct WonderCard gDebugCard_Stamp =
{
    .flagId = 2,
    .iconSpecies = SPECIES_CHARMANDER,
    .idNumber = 333,
    .type = CARD_TYPE_STAMP,
    .bgType = 4,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 3,
    .titleText = _("ゲーフリ スタンプカード"),
    .subtitleText = _("もらった ばんごう"),
    .bodyText =
    {
        __("01234567890123456789"),
        __("01234567890123456789"),
        __("01234567890123456789"),
        __("01234567890123456789"),
    },
    .footerLine1Text = _("スタンプを あつめてね"),
    .footerLine2Text = {0},
};

const struct WonderCard gDebugCard_Battle =
{
    .flagId = 3,
    .iconSpecies = SPECIES_SQUIRTLE,
    .idNumber = 333,
    .type = CARD_TYPE_LINK_STAT,
    .bgType = 7,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 0,
    .titleText = _("ゲーフリ たいせんカード"),
    .subtitleText = _("もらった ばんごう"),
    .bodyText =
    {
        __("01234567890123456789"),
        __("01234567890123456789"),
        __("01234567890123456789"),
        __("01234567890123456789"),
    },
    .footerLine1Text = _("がんばって たいせん しよう"),
    .footerLine2Text = {0},
};

const struct WonderCard gDebugCard_AuroraTicket =
{
    .flagId = 1000,
    .iconSpecies = 0xFFFF,
    .idNumber = 1234,
    .type = CARD_TYPE_GIFT,
    .bgType = 0,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 0,
    .titleText = _("オーロラチケット はいふ カード"),
    .subtitleText = _("もらった ばんごう"),
    .bodyText =
    {
        __("ポケセン2かいに チケットが"),
        __("きみあてに おくられて きた！"),
        __("デオキシスは どこに いるのか？"),
        __("それは じぶんの めで たしかめてみよう"),
    },
    .footerLine1Text = __("このカードを すてると チケットを"),
    .footerLine2Text = __("もらえなく なるので ちゅういしよう！"),
};

const struct WonderCard gDebugCard_MysticTicket =
{
    .flagId = 1001,
    .iconSpecies = 0xFFFF,
    .idNumber = 1,
    .type = CARD_TYPE_GIFT,
    .bgType = 7,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 0,
    .titleText = _("しんぴのチケット はいふ カード"),
    .subtitleText = _("もらった ばんごう"),
    .bodyText =
    {
        __("ポケセン2かいに チケットが"),
        __("きみあてに おくられて きた！"),
        __("ホウオウ ルギアは どこに いるのか？"),
        __("それは じぶんの めで たしかめてみよう"),
    },
    .footerLine1Text = __("このカードを すてると チケットを"),
    .footerLine2Text = __("もらえなく なるので ちゅういしよう！"),
};

const struct WonderCard gDebugCard_AlteringCave =
{
    .flagId = 8,
    .iconSpecies = SPECIES_SHUCKLE,
    .idNumber = 0,
    .type = CARD_TYPE_GIFT,
    .bgType = 7,
    .sendType = SEND_TYPE_ALLOWED,
    .maxStamps = 0,
    .titleText = __("へんげのどうくつ カード"),
    .subtitleText = {0},
    .bodyText =
    {
        __("はずれのしま にある へんげのどうくつ"),
        __("で なにか いへんが おきたようだ！"),
        __("なにが おきたのか ポケセン2かいの"),
        __("はいたついん に きいてみよう！"),
    },
    .footerLine1Text = __("この カードは ともだちに"),
    .footerLine2Text = __("なんかいでも おくることが できるぞ！"),
};

const struct WonderNews gDebugNews_Sample =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 0,
    .titleText = _("サンプル ニュース"),
    .bodyText =
    {
        _("これは サンプルのニュース です"),
        _("いろいろ みんなに つたえるよ"),
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_Tokyo =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("サンプル ニュース"),
    .bodyText =
    {
        __("これは サンプルのニュース です"),
        __("ポケセントーキョーで はいふよてい！"),
        _("みんな おたのしみに！"),
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_OneStamp =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("スタンプラリーをしよう"),
    .bodyText =
    {
        __("いま スタンプは 1こ"),
        __("あと 2こ さがそう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_TwoStamps =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("スタンプラリーをしよう"),
    .bodyText =
    {
        __("いま スタンプは 2こ"),
        __("あと 1こ さがそう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_AllStamps =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("スタンプラリーをしよう"),
    .bodyText =
    {
        __("おめでとう！"),
        __("ついに スタンプを すべて あつめたね"),
        __("ジョイスポットと ふしぎなカードの"),
        __("つうしんを して ごほうびの"),
        __("カードを もらおう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_HatchEgg =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("スタンプラリーをしよう"),
    .bodyText =
    {
        __("いっしょうけんめい あるこう！！"),
        __("そして たまごを ふか させよう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_StampRally =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("スタンプラリーをしよう"),
    .bodyText =
    {
        __("ただいま スタンプラリーを"),
        __("かいさいちゅう！"),
        __("ジョイスポットから ふしぎなカードを"),
        __("よみこんで きみも スタンプラリーに"),
        __("さんかしよう！"),
        __("7つ すべての スタンプを あつめれば"),
        __("ポケモンの たまごが もらえるぞ！"),
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_SixOfSeven =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("スタンプラリーをしよう"),
    .bodyText =
    {
        __("いま スタンプは 6こ"),
        __("あと 1こ さがそう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_TwoOfSeven =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("スタンプラリーをしよう"),
    .bodyText =
    {
        __("いま スタンプは 2こ"),
        __("あと 5こ さがそう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_FourOfSeven =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("スタンプラリーをしよう"),
    .bodyText =
    {
        __("いま スタンプは 4こ"),
        __("あと 3こ さがそう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_ThreeOfSeven =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("スタンプラリーをしよう"),
    .bodyText =
    {
        __("いま スタンプは 3こ"),
        __("あと 4こ さがそう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_TwoOfSeven2 =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("スタンプラリーをしよう"),
    .bodyText =
    {
        __("いま スタンプは 2こ"),
        __("あと 5こ さがそう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_OneOfSeven =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("スタンプラリーをしよう"),
    .bodyText =
    {
        __("いま スタンプは 1こ"),
        __("あと 6こ さがそう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_Password =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = __("ナナシマ トレーナー ニュース"),
    .bodyText =
    {
        __("この あいことばを いれるとは！"),
        __("かわりに ひみつの あいことばを"),
        __("おしえて あげよう！"),
        __("あいことば1"),
        __("「すごい トレーナー くれ くれ」"),
        __("あいことば2"),
        __("「よわい トレーナー こい！ こい！」"),
        {0},
        __("この あいことばを フレンドリー"),
        __("ショップの アンケートに かいてみよう！"),
    },
};

const struct WonderNews gDebugNews_SecretPassword =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = __("ナナシマ トレーナー ニュース"),
    .bodyText =
    {
        __("あいことばを みつけて"),
        __("いろんな トレーナーと たたかおう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_SeviiTrainer =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = __("ナナシマ トレーナー ニュース"),
    .bodyText =
    {
        __("ただいま ナナシマで いろいろな"),
        __("トレーナーと たたかうことが できる"),
        __("ナナシマ トレーナー カードを"),
        __("はいしんちゅう！"),
        __("カードを こうしんして たたかおう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_BattleCount =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = __("ポケモン バトル ニュース！"),
    .bodyText =
    {
        __("ただいま たいせん たいかいようの"),
        __("たいせん カウント カードを"),
        __("はいしんちゅう！"),
        __("カードを こうしんして みんなと"),
        __("つうしん たいせんしよう！"),
        {0},
        {0},
        {0},
        {0},
        {0},
    },
};

const struct WonderNews gDebugNews_BattleRanking =
{
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = __("ポケモン バトル ランキング！"),
    .bodyText =
    {
        __("ただいまの たいせん ランキング"),
        __("なまえ   IDNO. かち  まけ"),
        __("1ゴニニゴ  00312 004 001"),
        __("2タヤマサ  01116 003 002"),
        __("3シゲシゲ  01001 003 002"),
        __("4エノモッチ 01010 003 001"),
        __("5カビシャン 00914 001 004"),
        __("あなたは げんざい"),
        __("らんがい です"),
        {0},
    },
};

const u16 gDebugStamps[][2] =
{
    { SPECIES_ARTICUNO, 1 },
    { SPECIES_ZAPDOS, 2 },
    { SPECIES_MOLTRES, 3 },
    { SPECIES_SUICUNE, 4 },
    { SPECIES_RAIKOU, 5 },
    { SPECIES_ENTEI, 6 },
    { SPECIES_MEW, 7 },
    { SPECIES_AERODACTYL, 8 },
    { SPECIES_KABUTOPS, 9 },
    { SPECIES_OMASTAR, 10 },
};

const u16 gDebugQuestionnaires[][NUM_QUESTIONNAIRE_WORDS] =
{
    { EC_WORD_MUCH, EC_WORD_TRAINER, EC_WORD_GIMME, EC_WORD_GIMME },
    { EC_WORD_WEAK, EC_WORD_TRAINER, EC_WORD_COME_ON, EC_WORD_COME_ON },
    { EC_WORD_NEWS, EC_WORD_OF, EC_WORD_TIME, EC_WORD_THERE },
};

const struct BattleTowerEReaderTrainer gDebugTrainer_Level80 =
{
    .trainerClass = FACILITY_CLASS_LEADER_M,
    .name = _("ツヨシ"),
    .trainerId = { 0x26, 0x12, 0, 0 },
    .greeting = { EC_WORD_DECIDE, EC_WORD_GOOD, EC_WORD_QUES_EXCL, EC_WORD_MISS, EC_WORD_HERE_I_COME, EC_WORD_EXCL_EXCL },
    .farewellPlayerLost = { 7, 8, 9, 10, 11, 12 },
    .farewellPlayerWon = { 13, 14, 15, 16, 17, 18 },
    .party =
    {
        {
            .species = SPECIES_CHARIZARD,
            .moves = { MOVE_WING_ATTACK, MOVE_SLASH, MOVE_DRAGON_RAGE, MOVE_FIRE_SPIN },
            .level = 80,
            .otId = 0xC8CD0C1D,
            .hpIV = 2,
            .attackIV = 13,
            .defenseIV = 24,
            .speedIV = 31,
            .spAttackIV = 23,
            .spDefenseIV = 26,
            .nickname = __("リザードン${0x00}{0x03}{0x59}{0x00}{0xFF}"),
            .personality = 0x36DC6A84,
            .friendship = 70,
        },
        {
            .species = SPECIES_VENUSAUR,
            .moves = { MOVE_SWEET_SCENT, MOVE_GROWTH, MOVE_SYNTHESIS, MOVE_SOLAR_BEAM },
            .level = 80,
            .otId = 0xC8CD0C1D,
            .hpIV = 1,
            .attackIV = 23,
            .defenseIV = 9,
            .speedIV = 1,
            .spAttackIV = 7,
            .spDefenseIV = 22,
            .nickname = __("フシギバナ${0x02}{0x02}{0xD4}{0x44}{0xFF}"),
            .personality = 0x4DCB5DFB,
            .friendship = 70,
        },
        {
            .species = SPECIES_BLASTOISE,
            .moves = { MOVE_PROTECT, MOVE_RAIN_DANCE, MOVE_SKULL_BASH, MOVE_HYDRO_PUMP },
            .level = 80,
            .otId = 0xC8CD0C1D,
            .hpIV = 10,
            .attackIV = 28,
            .defenseIV = 25,
            .speedIV = 14,
            .spAttackIV = 15,
            .spDefenseIV = 10,
            .nickname = __("カメックス${0x02}{0x02}{0x38}{0x45}{0xFF}"),
            .personality = 0xF1361804,
            .friendship = 70,
        },
    },
    .checksum = 0xD87BF80C,
};

const struct BattleTowerEReaderTrainer gDebugTrainer_Level10 =
{
    .trainerClass = FACILITY_CLASS_LEADER_M,
    .name = _("ヤサオ"),
    .trainerId = { 0x26, 0x12, 0, 0 },
    .greeting = { EC_WORD_DECIDE, EC_WORD_GOOD, EC_WORD_QUES_EXCL, EC_WORD_MISS, EC_WORD_HERE_I_COME, EC_WORD_EXCL_EXCL },
    .farewellPlayerLost = { 7, 8, 9, 10, 11, 12 },
    .farewellPlayerWon = { 13, 14, 15, 16, 17, 18 },
    .party =
    {
        {
            .species = SPECIES_CHARMANDER,
            .moves = { MOVE_SCRATCH, MOVE_GROWL, MOVE_EMBER, MOVE_NONE },
            .level = 10,
            .otId = 0xC8CD0C1D,
            .hpIV = 28,
            .attackIV = 31,
            .defenseIV = 2,
            .speedIV = 19,
            .spAttackIV = 11,
            .spDefenseIV = 8,
            .nickname = __("ヒトカゲ${0x5E}{0x00}{0x03}{0x4D}{0x00}{0xFF}"),
            .personality = 0x2DA7F4DD,
            .friendship = 70,
        },
        {
            .species = SPECIES_BULBASAUR,
            .moves = { MOVE_TACKLE, MOVE_GROWL, MOVE_LEECH_SEED, MOVE_VINE_WHIP },
            .level = 10,
            .otId = 0xC8CD0C1D,
            .hpIV = 27,
            .attackIV = 16,
            .defenseIV = 24,
            .speedIV = 5,
            .spAttackIV = 21,
            .spDefenseIV = 7,
            .nickname = __("フシギダネ${0x02}{0x02}{0xD4}{0x44}{0xFF}"),
            .personality = 0x65B08C9F,
            .friendship = 70,
        },
        {
            .species = SPECIES_SQUIRTLE,
            .moves = { MOVE_TACKLE, MOVE_TAIL_WHIP, MOVE_BUBBLE, MOVE_WITHDRAW },
            .level = 10,
            .otId = 0xC8CD0C1D,
            .hpIV = 19,
            .attackIV = 30,
            .defenseIV = 1,
            .speedIV = 8,
            .spAttackIV = 23,
            .spDefenseIV = 21,
            .nickname = __("ゼニガメ${0x45}{0x02}{0x02}{0x38}{0x45}{0xFF}"),
            .personality = 0x9A7DA903,
            .friendship = 70,
        },
    },
    .checksum = 0x6CE41C53,
};
