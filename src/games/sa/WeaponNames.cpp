#include "games/sa/WeaponNames.h"

#include <plugin.h>
#include <eWeaponType.h>

#include <algorithm>
#include <array>

namespace parallax::sa::weapon_names
{
    namespace
    {
        using localization::Same;
        using localization::Text;

        struct Name
        {
            int type;
            Text text;
        };

        constexpr Text kToy{"Toy", "Jouet", "Spielzeug", "Giocattolo", "Juguete", "Іграшка", "Игрушка", "Brinquedo"};
        constexpr Text kExplosives{"Satchel Charges", "Charges explosives", "Haftladungen", "Cariche esplosive",
                                   "Cargas explosivas", "Вибухівка", "Взрывчатка", "Explosivos"};

        constexpr std::array kNames{
            Name{WEAPONTYPE_UNARMED, {"None", "Aucune", "Keine", "Nessuna", "Ninguna", "Немає", "Нет", "Nenhuma"}},
            Name{WEAPONTYPE_BRASSKNUCKLE, {"Brass Knuckles", "Poing américain", "Schlagring", "Tirapugni", "Puño americano",
                                       "Кастет", "Кастет", "Soco-inglês"}},
            Name{WEAPONTYPE_GOLFCLUB, {"Golf Club", "Club de golf", "Golfschläger", "Mazza da golf", "Palo de golf",
                                   "Ключка для гольфу", "Клюшка для гольфа", "Taco de golfe"}},
            Name{WEAPONTYPE_NIGHTSTICK, {"Nightstick", "Matraque", "Schlagstock", "Manganello", "Porra", "Кийок", "Дубинка",
                                     "Cassetete"}},
            Name{WEAPONTYPE_KNIFE, {"Knife", "Couteau", "Messer", "Coltello", "Cuchillo", "Ніж", "Нож", "Faca"}},
            Name{WEAPONTYPE_BASEBALLBAT, {"Baseball Bat", "Batte de baseball", "Baseballschläger", "Mazza da baseball",
                                      "Bate de béisbol", "Бейсбольна бита", "Бейсбольная бита", "Taco de beisebol"}},
            Name{WEAPONTYPE_SHOVEL, {"Shovel", "Pelle", "Schaufel", "Pala", "Pala", "Лопата", "Лопата", "Pá"}},
            Name{WEAPONTYPE_POOLCUE, {"Pool Cue", "Queue de billard", "Billardqueue", "Stecca da biliardo", "Taco de billar",
                                  "Більярдний кий", "Бильярдный кий", "Taco de sinuca"}},
            Name{WEAPONTYPE_KATANA, Same("Katana", "Катана", "Катана")},
            Name{WEAPONTYPE_CHAINSAW, {"Chainsaw", "Tronçonneuse", "Kettensäge", "Motosega", "Motosierra", "Бензопила", "Бензопила",
                                   "Motosserra"}},
            Name{WEAPONTYPE_DILDO1, kToy},
            Name{WEAPONTYPE_DILDO2, kToy},
            Name{WEAPONTYPE_VIBE1, kToy},
            Name{WEAPONTYPE_VIBE2, kToy},
            Name{WEAPONTYPE_FLOWERS, {"Flowers", "Fleurs", "Blumen", "Fiori", "Flores", "Квіти", "Цветы", "Flores"}},
            Name{WEAPONTYPE_CANE, {"Cane", "Canne", "Gehstock", "Bastone", "Bastón", "Тростина", "Трость", "Bengala"}},
            Name{WEAPONTYPE_GRENADE, {"Grenades", "Grenades", "Granaten", "Granate", "Granadas", "Гранати", "Гранаты", "Granadas"}},
            Name{WEAPONTYPE_TEARGAS, {"Tear Gas", "Gaz lacrymogène", "Tränengas", "Gas lacrimogeno", "Gas lacrimógeno",
                                  "Сльозогінний газ", "Слезоточивый газ", "Gás lacrimogêneo"}},
            Name{WEAPONTYPE_MOLOTOV, {"Molotov Cocktails", "Cocktails Molotov", "Molotowcocktails", "Bottiglie Molotov",
                                  "Cócteles molotov", "Коктейлі Молотова", "Коктейли Молотова", "Coquetéis molotov"}},
            Name{WEAPONTYPE_PISTOL, {"Pistol", "Pistolet", "Pistole", "Pistola", "Pistola", "Пістолет", "Пистолет", "Pistola"}},
            Name{WEAPONTYPE_PISTOL_SILENCED, {"Silenced Pistol", "Pistolet à silencieux", "Pistole mit Schalldämpfer",
                                          "Pistola silenziata", "Pistola con silenciador", "Пістолет із глушником",
                                          "Пистолет с глушителем", "Pistola com silenciador"}},
            Name{WEAPONTYPE_DESERT_EAGLE, Same("Desert Eagle")},
            Name{WEAPONTYPE_SHOTGUN, {"Shotgun", "Fusil à pompe", "Schrotflinte", "Fucile a pompa", "Escopeta", "Дробовик",
                                  "Дробовик", "Escopeta"}},
            Name{WEAPONTYPE_SAWNOFF, {"Sawn-off Shotgun", "Canon scié", "Abgesägte Schrotflinte", "Fucile a canne mozze",
                                          "Escopeta recortada", "Обріз", "Обрез", "Escopeta serrada"}},
            Name{WEAPONTYPE_SPAS12, {"Combat Shotgun", "Fusil de combat", "Kampfschrotflinte", "Fucile da combattimento",
                                         "Escopeta de combate", "Бойовий дробовик", "Боевой дробовик", "Escopeta de combate"}},
            Name{WEAPONTYPE_MICRO_UZI, Same("Micro Uzi", "Мікро-Узі", "Микро-Узи")},
            Name{WEAPONTYPE_MP5, Same("MP5")},
            Name{WEAPONTYPE_AK47, Same("AK-47")},
            Name{WEAPONTYPE_M4, Same("M4")},
            Name{WEAPONTYPE_TEC9, Same("Tec-9")},
            Name{WEAPONTYPE_COUNTRYRIFLE, {"Country Rifle", "Fusil de chasse", "Jagdgewehr", "Fucile da caccia", "Rifle de caza",
                                       "Мисливська рушниця", "Охотничье ружьё", "Rifle de caça"}},
            Name{WEAPONTYPE_SNIPERRIFLE, {"Sniper Rifle", "Fusil de précision", "Scharfschützengewehr", "Fucile di precisione",
                                      "Rifle de francotirador", "Снайперська гвинтівка", "Снайперская винтовка",
                                      "Rifle de precisão"}},
            Name{WEAPONTYPE_RLAUNCHER, {"Rocket Launcher", "Lance-roquettes", "Raketenwerfer", "Lanciarazzi", "Lanzacohetes",
                                    "Гранатомет", "Гранатомёт", "Lança-foguetes"}},
            Name{WEAPONTYPE_RLAUNCHER_HS, {"Missile Launcher", "Lance-missiles", "Lenkraketenwerfer", "Lanciamissili",
                                       "Lanzamisiles", "Самонавідні ракети", "Самонаводящиеся ракеты", "Lança-mísseis"}},
            Name{WEAPONTYPE_FTHROWER, {"Flamethrower", "Lance-flammes", "Flammenwerfer", "Lanciafiamme", "Lanzallamas", "Вогнемет",
                                   "Огнемёт", "Lança-chamas"}},
            Name{WEAPONTYPE_MINIGUN, Same("Minigun", "Мініган", "Миниган")},
            Name{WEAPONTYPE_SATCHEL_CHARGE, kExplosives},
            Name{WEAPONTYPE_DETONATOR, kExplosives},
            Name{WEAPONTYPE_SPRAYCAN, {"Spray Can", "Bombe de peinture", "Sprühdose", "Bomboletta spray", "Bote de espray",
                                   "Балончик із фарбою", "Баллончик с краской", "Lata de spray"}},
            Name{WEAPONTYPE_EXTINGUISHER, {"Fire Extinguisher", "Extincteur", "Feuerlöscher", "Estintore", "Extintor",
                                       "Вогнегасник", "Огнетушитель", "Extintor"}},
            Name{WEAPONTYPE_CAMERA, {"Camera", "Appareil photo", "Kamera", "Macchina fotografica", "Cámara", "Фотоапарат",
                                 "Фотоаппарат", "Câmera"}},
            Name{WEAPONTYPE_NIGHTVISION, {"Night Vision", "Vision nocturne", "Nachtsichtgerät", "Visore notturno",
                                      "Visión nocturna", "Прилад нічного бачення", "Прибор ночного видения", "Visão noturna"}},
            Name{WEAPONTYPE_INFRARED, {"Thermal Goggles", "Lunettes thermiques", "Wärmebildgerät", "Visore termico",
                                   "Visión térmica", "Тепловізор", "Тепловизор", "Visão térmica"}},
            Name{WEAPONTYPE_PARACHUTE, {"Parachute", "Parachute", "Fallschirm", "Paracadute", "Paracaídas", "Парашут", "Парашют",
                                    "Paraquedas"}},
        };
    }

    const Text& Of(int type)
    {
        static constexpr Text kNone;
        const auto found = std::ranges::find(kNames, type, &Name::type);
        return found != kNames.end() ? found->text : kNone;
    }
}
