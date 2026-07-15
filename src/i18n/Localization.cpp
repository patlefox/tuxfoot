#include "i18n/Localization.h"

#include <QLocale>

Localization::Localization(QObject *parent) : QObject(parent)
{
    buildDictionary();
    lang_ = detectLanguage(dict_);
}

QString Localization::t(const QString &key) const
{
    const auto &table = dict_.value(lang_);
    if (table.contains(key))
        return table.value(key);
    return dict_.value(QStringLiteral("en")).value(key, key); // repli anglais
}

QString Localization::detectLanguage(const QHash<QString, QHash<QString, QString>> &dict)
{
    // On parcourt les langues préférées du système, dans l'ordre.
    const QStringList prefs = QLocale::system().uiLanguages();
    for (const QString &pref : prefs) {
        QString code = pref.left(2).toLower();
        if (code == QLatin1String("nb") || code == QLatin1String("nn"))
            code = QStringLiteral("no");     // norvégien
        if (dict.contains(code))
            return code;
    }
    return QStringLiteral("en"); // anglais par défaut
}

void Localization::buildDictionary()
{
    dict_[QStringLiteral("en")] = {
        {"subtitle", "3D football with Tux"},
        {"mode_header", "Mode  (keys 1 / 2 / 3)"},
        {"mode_1p", "1 player (vs AI)"},
        {"mode_coop", "2 players — cooperative"},
        {"mode_versus", "2 players — versus"},
        {"diff_header", "AI difficulty  (keys 4 / 5 / 6)"},
        {"diff_easy", "Easy"}, {"diff_normal", "Normal"}, {"diff_hard", "Hard"},
        {"play_hint", "Enter to play  ·  Esc to quit"},
        {"team_red", "Red"}, {"team_blue", "Blue"},
        {"half", "Half"}, {"goal", "GOAL!"}, {"kickoff", "Kick-off"},
        {"pause_msg", "Paused\n\nP: resume   ·   Esc: menu"},
        {"fulltime", "Full time"},
        {"win_red", "Red wins!"}, {"win_blue", "Blue wins!"}, {"draw", "Draw"},
        {"menu_to", "Enter: menu"},
        {"controls", "P1 (yellow): move · sprint · shoot\nP2 (cyan): arrows · sprint · shoot\nP: pause   ·   Esc: menu"},
        {"btn_start", "Start game"}, {"btn_resume", "Resume game"},
        {"btn_quit", "Quit"}, {"btn_keys", "Controls"},
        {"keys_title", "Controls settings"}, {"press_key", "Press a key…"},
        {"reset", "Reset"}, {"back", "Back"},
        {"player1", "Player 1"}, {"player2", "Player 2"},
        {"act_up", "Up"}, {"act_down", "Down"}, {"act_left", "Left"},
        {"act_right", "Right"}, {"act_sprint", "Sprint"}, {"act_kick", "Shoot"},
        {"team_name", "Team 1 name"}, {"team_name2", "Team 2 name"},
        {"team_cpu", "Computer"}, {"wins_suffix", "wins!"},
        {"duration_header", "Match duration"}, {"min", "min"},
        {"btn_validate", "Confirm names"},
    };

    dict_[QStringLiteral("fr")] = {
        {"subtitle", "Football en 3D avec Tux"},
        {"mode_header", "Mode  (touches 1 / 2 / 3)"},
        {"mode_1p", "1 joueur (vs IA)"},
        {"mode_coop", "2 joueurs — coopératif"},
        {"mode_versus", "2 joueurs — versus"},
        {"diff_header", "Difficulté IA  (touches 4 / 5 / 6)"},
        {"diff_easy", "Facile"}, {"diff_normal", "Normal"}, {"diff_hard", "Difficile"},
        {"play_hint", "Entrée pour jouer  ·  Échap pour quitter"},
        {"team_red", "Rouge"}, {"team_blue", "Bleu"},
        {"half", "Mi-temps"}, {"goal", "BUT !"}, {"kickoff", "Coup d'envoi"},
        {"pause_msg", "Pause\n\nP : reprendre   ·   Échap : menu"},
        {"fulltime", "Fin du match"},
        {"win_red", "Rouge gagne !"}, {"win_blue", "Bleu gagne !"}, {"draw", "Match nul"},
        {"menu_to", "Entrée : menu"},
        {"controls", "J1 (jaune) : déplacement · sprint · tir\nJ2 (cyan) : flèches · sprint · tir\nP : pause   ·   Échap : menu"},
        {"btn_start", "Démarrer la partie"}, {"btn_resume", "Continuer la partie"},
        {"btn_quit", "Quitter"}, {"btn_keys", "Touches"},
        {"keys_title", "Réglage des touches"}, {"press_key", "Appuyez sur une touche…"},
        {"reset", "Réinitialiser"}, {"back", "Retour"},
        {"player1", "Joueur 1"}, {"player2", "Joueur 2"},
        {"act_up", "Haut"}, {"act_down", "Bas"}, {"act_left", "Gauche"},
        {"act_right", "Droite"}, {"act_sprint", "Sprint"}, {"act_kick", "Tir"},
        {"team_name", "Nom de l'équipe 1"}, {"team_name2", "Nom de l'équipe 2"},
        {"team_cpu", "Ordinateur"}, {"wins_suffix", "gagne !"},
        {"duration_header", "Durée du match"}, {"min", "min"},
        {"btn_validate", "Valider les noms"},
    };

    dict_[QStringLiteral("de")] = {
        {"subtitle", "3D-Fußball mit Tux"},
        {"mode_header", "Modus  (Tasten 1 / 2 / 3)"},
        {"mode_1p", "1 Spieler (gegen KI)"},
        {"mode_coop", "2 Spieler — Koop"},
        {"mode_versus", "2 Spieler — Gegeneinander"},
        {"diff_header", "KI-Schwierigkeit  (Tasten 4 / 5 / 6)"},
        {"diff_easy", "Leicht"}, {"diff_normal", "Normal"}, {"diff_hard", "Schwer"},
        {"play_hint", "Enter zum Spielen  ·  Esc zum Beenden"},
        {"team_red", "Rot"}, {"team_blue", "Blau"},
        {"half", "Halbzeit"}, {"goal", "TOR!"}, {"kickoff", "Anstoß"},
        {"pause_msg", "Pause\n\nP: fortsetzen   ·   Esc: Menü"},
        {"fulltime", "Spielende"},
        {"win_red", "Rot gewinnt!"}, {"win_blue", "Blau gewinnt!"}, {"draw", "Unentschieden"},
        {"menu_to", "Enter: Menü"},
        {"controls", "S1 (gelb): Bewegung · Sprint · Schuss\nS2 (cyan): Pfeile · Sprint · Schuss\nP: Pause   ·   Esc: Menü"},
    };

    dict_[QStringLiteral("es")] = {
        {"subtitle", "Fútbol 3D con Tux"},
        {"mode_header", "Modo  (teclas 1 / 2 / 3)"},
        {"mode_1p", "1 jugador (vs IA)"},
        {"mode_coop", "2 jugadores — cooperativo"},
        {"mode_versus", "2 jugadores — versus"},
        {"diff_header", "Dificultad IA  (teclas 4 / 5 / 6)"},
        {"diff_easy", "Fácil"}, {"diff_normal", "Normal"}, {"diff_hard", "Difícil"},
        {"play_hint", "Enter para jugar  ·  Esc para salir"},
        {"team_red", "Rojo"}, {"team_blue", "Azul"},
        {"half", "Tiempo"}, {"goal", "¡GOL!"}, {"kickoff", "Saque inicial"},
        {"pause_msg", "Pausa\n\nP: reanudar   ·   Esc: menú"},
        {"fulltime", "Final del partido"},
        {"win_red", "¡Gana Rojo!"}, {"win_blue", "¡Gana Azul!"}, {"draw", "Empate"},
        {"menu_to", "Enter: menú"},
        {"controls", "J1 (amarillo): mover · esprint · tiro\nJ2 (cian): flechas · esprint · tiro\nP: pausa   ·   Esc: menú"},
    };

    dict_[QStringLiteral("it")] = {
        {"subtitle", "Calcio 3D con Tux"},
        {"mode_header", "Modalità  (tasti 1 / 2 / 3)"},
        {"mode_1p", "1 giocatore (vs IA)"},
        {"mode_coop", "2 giocatori — cooperativa"},
        {"mode_versus", "2 giocatori — sfida"},
        {"diff_header", "Difficoltà IA  (tasti 4 / 5 / 6)"},
        {"diff_easy", "Facile"}, {"diff_normal", "Normale"}, {"diff_hard", "Difficile"},
        {"play_hint", "Invio per giocare  ·  Esc per uscire"},
        {"team_red", "Rosso"}, {"team_blue", "Blu"},
        {"half", "Tempo"}, {"goal", "GOL!"}, {"kickoff", "Calcio d'inizio"},
        {"pause_msg", "Pausa\n\nP: riprendi   ·   Esc: menu"},
        {"fulltime", "Fine partita"},
        {"win_red", "Vince il Rosso!"}, {"win_blue", "Vince il Blu!"}, {"draw", "Pareggio"},
        {"menu_to", "Invio: menu"},
        {"controls", "G1 (giallo): movimento · scatto · tiro\nG2 (ciano): frecce · scatto · tiro\nP: pausa   ·   Esc: menu"},
    };

    dict_[QStringLiteral("pt")] = {
        {"subtitle", "Futebol 3D com o Tux"},
        {"mode_header", "Modo  (teclas 1 / 2 / 3)"},
        {"mode_1p", "1 jogador (vs IA)"},
        {"mode_coop", "2 jogadores — cooperativo"},
        {"mode_versus", "2 jogadores — versus"},
        {"diff_header", "Dificuldade IA  (teclas 4 / 5 / 6)"},
        {"diff_easy", "Fácil"}, {"diff_normal", "Normal"}, {"diff_hard", "Difícil"},
        {"play_hint", "Enter para jogar  ·  Esc para sair"},
        {"team_red", "Vermelho"}, {"team_blue", "Azul"},
        {"half", "Parte"}, {"goal", "GOLO!"}, {"kickoff", "Pontapé de saída"},
        {"pause_msg", "Pausa\n\nP: retomar   ·   Esc: menu"},
        {"fulltime", "Fim do jogo"},
        {"win_red", "Vermelho vence!"}, {"win_blue", "Azul vence!"}, {"draw", "Empate"},
        {"menu_to", "Enter: menu"},
        {"controls", "J1 (amarelo): mover · sprint · remate\nJ2 (ciano): setas · sprint · remate\nP: pausa   ·   Esc: menu"},
    };

    dict_[QStringLiteral("nl")] = {
        {"subtitle", "3D-voetbal met Tux"},
        {"mode_header", "Modus  (toetsen 1 / 2 / 3)"},
        {"mode_1p", "1 speler (tegen AI)"},
        {"mode_coop", "2 spelers — coöperatief"},
        {"mode_versus", "2 spelers — tegen elkaar"},
        {"diff_header", "AI-moeilijkheid  (toetsen 4 / 5 / 6)"},
        {"diff_easy", "Makkelijk"}, {"diff_normal", "Normaal"}, {"diff_hard", "Moeilijk"},
        {"play_hint", "Enter om te spelen  ·  Esc om te stoppen"},
        {"team_red", "Rood"}, {"team_blue", "Blauw"},
        {"half", "Helft"}, {"goal", "DOELPUNT!"}, {"kickoff", "Aftrap"},
        {"pause_msg", "Pauze\n\nP: hervatten   ·   Esc: menu"},
        {"fulltime", "Einde wedstrijd"},
        {"win_red", "Rood wint!"}, {"win_blue", "Blauw wint!"}, {"draw", "Gelijkspel"},
        {"menu_to", "Enter: menu"},
        {"controls", "S1 (geel): bewegen · sprint · schot\nS2 (cyaan): pijlen · sprint · schot\nP: pauze   ·   Esc: menu"},
    };

    dict_[QStringLiteral("pl")] = {
        {"subtitle", "Piłka nożna 3D z Tuksem"},
        {"mode_header", "Tryb  (klawisze 1 / 2 / 3)"},
        {"mode_1p", "1 gracz (vs AI)"},
        {"mode_coop", "2 graczy — kooperacja"},
        {"mode_versus", "2 graczy — pojedynek"},
        {"diff_header", "Poziom AI  (klawisze 4 / 5 / 6)"},
        {"diff_easy", "Łatwy"}, {"diff_normal", "Normalny"}, {"diff_hard", "Trudny"},
        {"play_hint", "Enter, aby grać  ·  Esc, aby wyjść"},
        {"team_red", "Czerwoni"}, {"team_blue", "Niebiescy"},
        {"half", "Połowa"}, {"goal", "GOL!"}, {"kickoff", "Rozpoczęcie"},
        {"pause_msg", "Pauza\n\nP: wznów   ·   Esc: menu"},
        {"fulltime", "Koniec meczu"},
        {"win_red", "Wygrywają Czerwoni!"}, {"win_blue", "Wygrywają Niebiescy!"}, {"draw", "Remis"},
        {"menu_to", "Enter: menu"},
        {"controls", "G1 (żółty): ruch · sprint · strzał\nG2 (cyjan): strzałki · sprint · strzał\nP: pauza   ·   Esc: menu"},
    };

    dict_[QStringLiteral("sv")] = {
        {"subtitle", "3D-fotboll med Tux"},
        {"mode_header", "Läge  (tangenter 1 / 2 / 3)"},
        {"mode_1p", "1 spelare (mot AI)"},
        {"mode_coop", "2 spelare — samarbete"},
        {"mode_versus", "2 spelare — mot varandra"},
        {"diff_header", "AI-svårighet  (tangenter 4 / 5 / 6)"},
        {"diff_easy", "Lätt"}, {"diff_normal", "Normal"}, {"diff_hard", "Svår"},
        {"play_hint", "Enter för att spela  ·  Esc för att avsluta"},
        {"team_red", "Röd"}, {"team_blue", "Blå"},
        {"half", "Halvlek"}, {"goal", "MÅL!"}, {"kickoff", "Avspark"},
        {"pause_msg", "Paus\n\nP: fortsätt   ·   Esc: meny"},
        {"fulltime", "Matchslut"},
        {"win_red", "Röd vinner!"}, {"win_blue", "Blå vinner!"}, {"draw", "Oavgjort"},
        {"menu_to", "Enter: meny"},
        {"controls", "S1 (gul): rörelse · sprint · skott\nS2 (cyan): pilar · sprint · skott\nP: paus   ·   Esc: meny"},
    };

    dict_[QStringLiteral("da")] = {
        {"subtitle", "3D-fodbold med Tux"},
        {"mode_header", "Tilstand  (taster 1 / 2 / 3)"},
        {"mode_1p", "1 spiller (mod AI)"},
        {"mode_coop", "2 spillere — samarbejde"},
        {"mode_versus", "2 spillere — mod hinanden"},
        {"diff_header", "AI-sværhedsgrad  (taster 4 / 5 / 6)"},
        {"diff_easy", "Let"}, {"diff_normal", "Normal"}, {"diff_hard", "Svær"},
        {"play_hint", "Enter for at spille  ·  Esc for at afslutte"},
        {"team_red", "Rød"}, {"team_blue", "Blå"},
        {"half", "Halvleg"}, {"goal", "MÅL!"}, {"kickoff", "Kickoff"},
        {"pause_msg", "Pause\n\nP: fortsæt   ·   Esc: menu"},
        {"fulltime", "Kampen er slut"},
        {"win_red", "Rød vinder!"}, {"win_blue", "Blå vinder!"}, {"draw", "Uafgjort"},
        {"menu_to", "Enter: menu"},
        {"controls", "S1 (gul): bevægelse · sprint · skud\nS2 (cyan): pile · sprint · skud\nP: pause   ·   Esc: menu"},
    };

    dict_[QStringLiteral("no")] = {
        {"subtitle", "3D-fotball med Tux"},
        {"mode_header", "Modus  (taster 1 / 2 / 3)"},
        {"mode_1p", "1 spiller (mot KI)"},
        {"mode_coop", "2 spillere — samarbeid"},
        {"mode_versus", "2 spillere — mot hverandre"},
        {"diff_header", "KI-vanskelighet  (taster 4 / 5 / 6)"},
        {"diff_easy", "Lett"}, {"diff_normal", "Normal"}, {"diff_hard", "Vanskelig"},
        {"play_hint", "Enter for å spille  ·  Esc for å avslutte"},
        {"team_red", "Rød"}, {"team_blue", "Blå"},
        {"half", "Omgang"}, {"goal", "MÅL!"}, {"kickoff", "Avspark"},
        {"pause_msg", "Pause\n\nP: fortsett   ·   Esc: meny"},
        {"fulltime", "Kampslutt"},
        {"win_red", "Rød vinner!"}, {"win_blue", "Blå vinner!"}, {"draw", "Uavgjort"},
        {"menu_to", "Enter: meny"},
        {"controls", "S1 (gul): bevegelse · sprint · skudd\nS2 (cyan): piler · sprint · skudd\nP: pause   ·   Esc: meny"},
    };

    dict_[QStringLiteral("fi")] = {
        {"subtitle", "3D-jalkapallo Tuxin kanssa"},
        {"mode_header", "Tila  (näppäimet 1 / 2 / 3)"},
        {"mode_1p", "1 pelaaja (vs tekoäly)"},
        {"mode_coop", "2 pelaajaa — yhteistyö"},
        {"mode_versus", "2 pelaajaa — vastakkain"},
        {"diff_header", "Tekoälyn vaikeus  (näppäimet 4 / 5 / 6)"},
        {"diff_easy", "Helppo"}, {"diff_normal", "Normaali"}, {"diff_hard", "Vaikea"},
        {"play_hint", "Enter pelataksesi  ·  Esc lopettaaksesi"},
        {"team_red", "Punainen"}, {"team_blue", "Sininen"},
        {"half", "Puoliaika"}, {"goal", "MAALI!"}, {"kickoff", "Aloituspotku"},
        {"pause_msg", "Tauko\n\nP: jatka   ·   Esc: valikko"},
        {"fulltime", "Ottelu päättyi"},
        {"win_red", "Punainen voittaa!"}, {"win_blue", "Sininen voittaa!"}, {"draw", "Tasapeli"},
        {"menu_to", "Enter: valikko"},
        {"controls", "P1 (keltainen): liike · spurtti · laukaus\nP2 (syaani): nuolet · spurtti · laukaus\nP: tauko   ·   Esc: valikko"},
    };

    dict_[QStringLiteral("cs")] = {
        {"subtitle", "3D fotbal s Tuxem"},
        {"mode_header", "Režim  (klávesy 1 / 2 / 3)"},
        {"mode_1p", "1 hráč (vs AI)"},
        {"mode_coop", "2 hráči — spolupráce"},
        {"mode_versus", "2 hráči — proti sobě"},
        {"diff_header", "Obtížnost AI  (klávesy 4 / 5 / 6)"},
        {"diff_easy", "Snadná"}, {"diff_normal", "Normální"}, {"diff_hard", "Těžká"},
        {"play_hint", "Enter pro hru  ·  Esc pro konec"},
        {"team_red", "Červení"}, {"team_blue", "Modří"},
        {"half", "Poločas"}, {"goal", "GÓL!"}, {"kickoff", "Výkop"},
        {"pause_msg", "Pauza\n\nP: pokračovat   ·   Esc: menu"},
        {"fulltime", "Konec zápasu"},
        {"win_red", "Vyhrávají Červení!"}, {"win_blue", "Vyhrávají Modří!"}, {"draw", "Remíza"},
        {"menu_to", "Enter: menu"},
        {"controls", "H1 (žlutý): pohyb · sprint · střela\nH2 (azurový): šipky · sprint · střela\nP: pauza   ·   Esc: menu"},
    };

    dict_[QStringLiteral("ro")] = {
        {"subtitle", "Fotbal 3D cu Tux"},
        {"mode_header", "Mod  (tastele 1 / 2 / 3)"},
        {"mode_1p", "1 jucător (vs IA)"},
        {"mode_coop", "2 jucători — cooperativ"},
        {"mode_versus", "2 jucători — versus"},
        {"diff_header", "Dificultate IA  (tastele 4 / 5 / 6)"},
        {"diff_easy", "Ușor"}, {"diff_normal", "Normal"}, {"diff_hard", "Greu"},
        {"play_hint", "Enter pentru a juca  ·  Esc pentru a ieși"},
        {"team_red", "Roșu"}, {"team_blue", "Albastru"},
        {"half", "Repriză"}, {"goal", "GOL!"}, {"kickoff", "Lovitura de start"},
        {"pause_msg", "Pauză\n\nP: reia   ·   Esc: meniu"},
        {"fulltime", "Final de meci"},
        {"win_red", "Roșu câștigă!"}, {"win_blue", "Albastru câștigă!"}, {"draw", "Egalitate"},
        {"menu_to", "Enter: meniu"},
        {"controls", "J1 (galben): mișcare · sprint · șut\nJ2 (cyan): săgeți · sprint · șut\nP: pauză   ·   Esc: meniu"},
    };

    dict_[QStringLiteral("el")] = {
        {"subtitle", "Ποδόσφαιρο 3D με τον Tux"},
        {"mode_header", "Λειτουργία  (πλήκτρα 1 / 2 / 3)"},
        {"mode_1p", "1 παίκτης (κατά AI)"},
        {"mode_coop", "2 παίκτες — συνεργασία"},
        {"mode_versus", "2 παίκτες — αναμέτρηση"},
        {"diff_header", "Δυσκολία AI  (πλήκτρα 4 / 5 / 6)"},
        {"diff_easy", "Εύκολο"}, {"diff_normal", "Κανονικό"}, {"diff_hard", "Δύσκολο"},
        {"play_hint", "Enter για παιχνίδι  ·  Esc για έξοδο"},
        {"team_red", "Κόκκινοι"}, {"team_blue", "Μπλε"},
        {"half", "Ημίχρονο"}, {"goal", "ΓΚΟΛ!"}, {"kickoff", "Έναρξη"},
        {"pause_msg", "Παύση\n\nP: συνέχεια   ·   Esc: μενού"},
        {"fulltime", "Τέλος αγώνα"},
        {"win_red", "Κερδίζουν οι Κόκκινοι!"}, {"win_blue", "Κερδίζουν οι Μπλε!"}, {"draw", "Ισοπαλία"},
        {"menu_to", "Enter: μενού"},
        {"controls", "P1 (κίτρινο): κίνηση · σπριντ · σουτ\nP2 (κυανό): βέλη · σπριντ · σουτ\nP: παύση   ·   Esc: μενού"},
    };

    dict_[QStringLiteral("hu")] = {
        {"subtitle", "3D foci Tuxszal"},
        {"mode_header", "Mód  (1 / 2 / 3 gombok)"},
        {"mode_1p", "1 játékos (gép ellen)"},
        {"mode_coop", "2 játékos — együttműködés"},
        {"mode_versus", "2 játékos — egymás ellen"},
        {"diff_header", "Gép nehézsége  (4 / 5 / 6 gombok)"},
        {"diff_easy", "Könnyű"}, {"diff_normal", "Normál"}, {"diff_hard", "Nehéz"},
        {"play_hint", "Enter a játékhoz  ·  Esc a kilépéshez"},
        {"team_red", "Piros"}, {"team_blue", "Kék"},
        {"half", "Félidő"}, {"goal", "GÓL!"}, {"kickoff", "Kezdőrúgás"},
        {"pause_msg", "Szünet\n\nP: folytatás   ·   Esc: menü"},
        {"fulltime", "Vége a meccsnek"},
        {"win_red", "A Piros nyer!"}, {"win_blue", "A Kék nyer!"}, {"draw", "Döntetlen"},
        {"menu_to", "Enter: menü"},
        {"controls", "J1 (sárga): mozgás · sprint · lövés\nJ2 (cián): nyilak · sprint · lövés\nP: szünet   ·   Esc: menü"},
    };
}
