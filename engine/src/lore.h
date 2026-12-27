#pragma once
#import <Foundation/Foundation.h>

// The order is shared with World::skills in arena.rs. Keep each title, its
// English name and the two in-game effects together when tuning the cards.
namespace lore {
static NSString* const title=@"호그와트 서바이벌";
static NSString* const patronus=@"익스펙토 패트로눔";
static NSString* const attacks[]={@"디멘터의 키스", @"서리의 창", @"절망의 고리", @"심연의 십자"};
static NSString* const evade[]={@"붉은 원 밖으로", @"푸른 선 밖으로 이동", @"고리 중앙이나 바깥으로", @"대각선으로 회피"};
static NSString* const mapName=@"호그와트 비밀 지도";
static NSString* const west=@"슬리데린 회랑";
static NSString* const east=@"래번클로 회랑";
static NSString* const library=@"도서관 금서 구역";
static NSString* const stairs=@"대계단";
static NSString* const locations[]={
  @"대연회장", @"현관 홀", stairs, @"움직이는 계단", @"회랑", @"동쪽 계단",
  library, @"서쪽 안뜰", @"호수 계단", @"검은 호숫가", @"호그와트 선착장",
  @"경기장 돌다리", @"퀴디치 경기장", @"호숫가 계단", @"퀴디치 경기장 상공", @"검은 호수 상공", @"호그와트 상공"
};
// These epithets belong to the elite encounters in this game.
static NSString* const elites[]={@"검은 호수의 망령", @"금지된 숲의 추적자", @"아즈카반의 간수장", @"아즈카반의 군주"};
struct Card {
  NSString* __unsafe_unretained name;
  NSString* __unsafe_unretained original;
  NSString* __unsafe_unretained effect;
  NSString* __unsafe_unretained detail;
};
static const Card training[]={
  {@"행복한 기억", @"A Happy Memory", @"수호신의 빛 피해량 +0.51", @"모든 자동 공격에 적용"},
  {@"무언 주문", @"Nonverbal Spells", @"주문 간격 17% 단축", @"수호신의 빛을 더 자주 발사"},
  {@"제미니오", @"Geminio", @"동시 공격 대상 +1", @"수호신의 빛을 하나 더 복제"},
  {@"덤블도어의 군대", @"Dumbledore’s Army", @"연쇄 공격 대상 +1", @"주변 디멘터에게 피해의 72% 전달"},
  {@"파이어볼트", @"Firebolt", @"이동 속도 +0.68 m/s", @"회피 대기 시간 0.23초 단축"},
  {@"루핀의 초콜릿", @"Lupin’s Chocolate", @"최대 정신력 +24", @"즉시 정신력 36 추가 회복"},
  {@"그리핀도르의 용기", @"Gryffindor’s Courage", @"은빛 사슴 수호 시간 +3초", @"피해 +1   ·   재사용 대기 1.4초 단축"},
  {@"아씨오", @"Accio", @"기억 조각 수집 반경 +2.3 m", @"멀리 있는 조각을 지팡이로 소환"}
};
static_assert(sizeof(training)/sizeof(Card)==8);
}
