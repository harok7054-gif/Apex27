#pragma once
namespace apex {
// Racing abbreviations, names, units and numbers are shared between locales.
inline bool same(const char* a,const char* b){
    while(*a&&*a==*b){++a;++b;}
    return *a==*b;
}
inline const char* korean(const char* s){
    struct Pair {const char* en;const char* ko;};
    constexpr static Pair dict[]={
        {"WORLD SERIES     /     2027","월드 시리즈     /     2027"},{"EXIT","나가기"},{"YOU","나"},{"BEST","최고"},{"LAP","랩"},{"GO","출발"},
        {"ROUNDS   01 - 12","라운드   01 - 12"},{"ROUNDS   13 - 24","라운드   13 - 24"},
        {"Bahrain","바레인"},{"Saudi Arabia","사우디아라비아"},{"Australia","호주"},{"Japan","일본"},
        {"China","중국"},{"Miami","마이애미"},{"Canada","캐나다"},{"Monaco","모나코"},
        {"Portugal","포르투갈"},{"Great Britain","영국"},{"Austria","오스트리아"},{"Belgium","벨기에"},
        {"Hungary","헝가리"},{"Italy","이탈리아"},{"Spain","스페인"},{"Azerbaijan","아제르바이잔"},
        {"Turkiye","튀르키예"},{"Singapore","싱가포르"},{"United States","미국"},{"Mexico","멕시코"},
        {"Brazil","브라질"},{"Las Vegas","라스베이거스"},{"Qatar","카타르"},{"Abu Dhabi","아부다비"},
        {"PRACTICE","연습"},{"STORY","스토리"},{"TIME ATTACK","타임어택"},
        {"TEAM GARAGE","팀 차고"},{"TEAM","팀"},{"DRIVER","드라이버"},{"TYRES","타이어"},
        {"DIFFICULTY","난이도"},{"GRID","상대 차량"},{"ASSISTS","주행 보조"},{"STEERING","조향 방식"},
        {"Club","입문"},{"Sport","중급"},{"Pro","전문가"},{"Solo","단독 주행"},
        {"5 rivals","AI 5대"},{"11 rivals","AI 11대"},{"21 rivals","AI 21대"},
        {"Manual","수동"},{"Steering","조향 보조"},{"Steer + brake","조향 + 제동"},
        {"Joystick","조이스틱"},{"Arrows","방향키"},{"Tilt","기기 기울기"},
        {"SETTINGS","설정"},{"SOUND ON","소리 켜짐"},{"SOUND OFF","소리 꺼짐"},{"MUTED","음소거"},
        {"START PRACTICE","연습 시작"},{"START TIME ATTACK","타임어택 시작"},{"RACE WEEKEND","경기 시작"},
        {"RACE TIME","경기 시간"},{"5 min","5분"},{"10 min","10분"},{"20 min","20분"},
        {"STANDINGS","시즌 순위"},{"FINAL STANDINGS","시즌 최종 순위"},{"RESET SEASON","시즌 초기화"},
        {"CHALLENGE","종목"},{"Fastest lap","한 랩 최단 기록"},{"3 laps total","3랩 합산 기록"},
        {"NICKNAME","닉네임"},{"EDIT","수정"},{"LOCAL TOP 10","기기 내 기록  TOP 10"},
        {"LOCAL RACE START","현지 결승 출발 시각"},{"LENGTH","서킷 길이"},{"SECTOR GATES","섹터 경계"},
        {"ENTER   Start      /      WASD   Drive      /      P   Pit","Enter  시작      /      WASD  주행      /      P  피트 예약"},
        {"DRIVING SETTINGS","주행 설정"},{"CENTRE TILT","기울기 보정"},
        {"VIEW   /   Chase","시점   /   추적"},{"VIEW   /   Onboard","시점   /   온보드"},{"VIEW   /   High chase","시점   /   높은 추적"},
        {"TOUCH   ON","터치 켜짐"},{"TOUCH   OFF","터치 꺼짐"},
        {"A D  /  ARROWS     Steer                     W S     Gas & brake","A D 또는 좌우 방향키   조향          W S   가속 · 제동"},
        {"SPACE     Boost          P     Pit call          T     Next tyre","Space   부스트          P   피트 예약          T   교체 타이어"},
        {"C     Camera               ESC     Pause       R     Retry","C   카메라          Esc   일시정지          R   재도전"},
        {"DONE","완료"},{"BACK","뒤로"},{"RETRY","재도전"},{"GARAGE","차고로"},{"RESUME","계속하기"},
        {"RESTART","다시 시작"},{"SESSION PAUSED","일시정지"},{"CHEQUERED FLAG","결승 결과"},
        {"NEXT ROUND","다음 경기"},{"SEASON COMPLETE","시즌 종료"},{"DRIVERS' CHAMPIONSHIP","드라이버 챔피언십"},
        {"POS","순위"},{"TIME","기록"},{"TYRE","타이어"},{"CAR","차량"},
        {"TIME ATTACK   /   TOP 10","타임어택   /   TOP 10"},{"NEW TOP 10","순위표 진입"},{"RUN COMPLETE","완주"},
        {"INVALID RUN","무효 기록"},{"LAP INVALID","무효 랩"},{"TYRE WEAR   /   PIT SOON","타이어 마모 경고  ·  피트 권장"},
        {"SOFT","소프트"},{"MEDIUM","미디엄"},{"HARD","하드"},{"PIT  [P]","피트 [P]"},{"PIT LOCK","정비 중"},
        {"CANCEL","취소"},{"CENTRE","보정"},{"BOOST","부스트"},{"CAM","시점"},{"GAS","가속"},{"BRAKE","제동"},
        {"2027   /   GRAND PRIX CALENDAR","2027   /   그랑프리 일정"},
        {"RESET CHAMPIONSHIP?","시즌을 초기화할까요?"},{"This clears season points and round results.","시즌 포인트와 라운드 결과가 사라집니다."},
        {"KEEP","취소"},{"RESET","초기화"},{"Use a name of 1 to 31 UTF-8 bytes","닉네임은 UTF-8 기준 1~31바이트입니다."},
        {"Save damaged. Using defaults.","저장 파일 손상으로 기본값을 사용합니다."},{"Backup save loaded","이전 저장본을 복원했습니다."},
        {"Storage unavailable. Session only.","저장 실패 · 현재 실행 중에만 보관됩니다."},
        {"First lights","첫 출발"},{"Find your rhythm","페이스 찾기"},{"Road to Europe","유럽으로"},{"Summer charge","여름의 승부"},
        {"The turning point","전환점"},{"Title pressure","타이틀 경쟁"},{"Final push","마지막 추격"},{"Last chance","최후의 기회"}
    };
    if(!*s||(*s>='0'&&*s<='9'&&s[1]==':'))return s;
    for(const Pair& pair:dict)if(s[0]==pair.en[0]&&same(s,pair.en))return pair.ko;
    return s;
}
}
