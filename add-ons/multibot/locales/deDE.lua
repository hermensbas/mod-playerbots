MultiBot.languages.deDE = {
    name = "Deutsch", -- in Latin letters: not every client can show the others
    info = {
        builds = "Talentvorlagen von NAME",
        buttonoptions = "|cffff0000Rechtsklick: Optionen|r",
        buttonoptionshide = "Minikarten-Schaltfläche ausblenden",
        buttonoptionshidetooltip =
            "Die MultiBot-Minikarten-Schaltfläche ausblenden oder anzeigen.\n" ..
            "(Linksklick: UI umschalten, Rechtsklick: Optionen öffnen)",
        buttontoggle = "|cff00ff00Linksklick: UI umschalten|r",
        classes = "Die Klassen stimmen nicht überein.",
        group = "Du bist in keiner Gruppe, also hört dich kein Bot.",
        hunterpetcreaturelist = "Haustierliste nach Name",
        hunterpetid = "Haustier-ID",
        hunterpetnewname = "Neuer Haustiername",
        hunterpetrandomfamily = "Zufällig nach Familie",
        inventory = "Inventar von NAME",
        inviting = "Lade NAME in die Gruppe ein.",
        itemdestroyalert = "Möchtest du diesen Gegenstand WIRKLICH zerstören?\n%s",
        itemsellalert = "Ich kann diesen Gegenstand nicht verkaufen.",
        keydestroyalert = "Ich verkaufe keine Schlüssel.",
        levels = "Die Level stimmen nicht überein.",
        macro = "Ich habe bereits das Maximum an privaten Makros.",
        nothing = "Nothing is saved in this Slot.",
        reward = "Wähle die Belohnungen",
        spellbook = "Zauberbuch von NAME",
        target = "Du hast kein Ziel.",
        wait = "Ich lade bereits Mitglieder ein, bitte warte bis ich fertig bin.",
        glyphs = {
            Major = "Erhebliche Glyphe",
            Minor = "Geringe Glyphe",
            level = "Stufe zu niedrig für diese Glyphe.",
            locked = "Dieser Sockel ist noch nicht freigeschaltet.",
            wrong = "Dieser Gegenstand passt nicht in diesen Platz."
        },
        raid = {
            auto = "Auto",
            class = "Klasse",
            group = "Gruppe",
            level = "Stufe",
            load = "Laden",
            plan = "Plan",
            ready = "Der Schlachtzug ist bereit.",
            save = "Speichern",
            saved = "Der Plan ist gespeichert.",
            score = "Wertung",
            self = "Setze zuerst dich selbst in den Plan."
        },
        shorts = {
            bag = "Bag",
            dur = "Dur",
            mp = "MP",
            xp = "XP"
        },
        talent = {
            Apply = "Ausführen",
            Copy = "Kopieren",
            DeathKnight1 = "|cffffcc00Blut|r",
            DeathKnight2 = "|cffffcc00Frost|r",
            DeathKnight3 = "|cffffcc00Unheilig|r",
            Druid1 = "|cffffcc00Gleichgewicht|r",
            Druid2 = "|cffffcc00Wilder Kampf|r",
            Druid3 = "|cffffcc00Wiederherstellung|r",
            Hunter1 = "|cffffcc00Tierherrschaft|r",
            Hunter2 = "|cffffcc00Treffsicherheit|r",
            Hunter3 = "|cffffcc00Überleben|r",
            Level = "Sein Level ist kleiner als 10.",
            Mage1 = "|cffffcc00Arkan|r",
            Mage2 = "|cffffcc00Feuer|r",
            Mage3 = "|cffffcc00Frost|r",
            OutOfRange = "Der Bot ist außer Reichweite.",
            Paladin1 = "|cffffcc00Heilig|r",
            Paladin2 = "|cffffcc00Schutz|r",
            Paladin3 = "|cffffcc00Vergeltung|r",
            Points = "|cffffcc00Unverteilte Talentpunkte: |r",
            Priest1 = "|cffffcc00Disziplin|r",
            Priest2 = "|cffffcc00Heilig|r",
            Priest3 = "|cffffcc00Schatten|r",
            Rogue1 = "|cffffcc00Meucheln|r",
            Rogue2 = "|cffffcc00Kampf|r",
            Rogue3 = "|cffffcc00Täuschung|r",
            Shaman1 = "|cffffcc00Elementar|r",
            Shaman2 = "|cffffcc00Verstärker|r",
            Shaman3 = "|cffffcc00Wiederherstellung|r",
            Title = "Talente von NAME",
            Warlock1 = "|cffffcc00Gebrechen|r",
            Warlock2 = "|cffffcc00Dämonologie|r",
            Warlock3 = "|cffffcc00Zerstörung|r",
            Warrior1 = "|cffffcc00Waffen|r",
            Warrior2 = "|cffffcc00Furor|r",
            Warrior3 = "|cffffcc00Schutz|r",
            empty = "Neu",
            glyphs = "Glyphen",
            talents = "Talente"
        }
    },
    tips = {
        menu = "|cffff0000Rechtsklick: Menü|r",
        default = "|cffff0000Rechtsklick: immer anzeigen|r",
        left = {
            default = "|cffff0000Linksklick: NAME|r",
            attack = "|cffff0000Linksklick: Alle greifen dein Ziel an|r",
            flee = "|cffff0000Linksklick: Alle fliehen|r",
            orders = "|cffff0000Linksklick: Die Bots folgen dir|r",
            formation = "|cffff0000Linksklick: Die Bots nennen ihre Formation|r",
            units = "|cffff0000Linksklick: Fragt alle Bots noch einmal|r",
            filter = "|cffff0000Linksklick: Alle Klassen|r",
            roster = "|cffff0000Linksklick: Die Bots deiner Gruppe|r"
        },
        follow =
            "Follow\n" ..
            "|cffffffffMit dieser Schaltfläche gibt man den Befehl zum Folgen.\n" ..
            "Dieses Kommando hebt den Passiv-Modus auf, in Kombination sollte Follow zuerst befohlen werden.\n" ..
            "Die Ausführreihenfolge zeigt die Empfänger des Befehls.|r\n" ..
            "\n" ..
            "|cffff0000Linksklicken um Follow auszuführen|r\n" ..
            "|cff999999(Ausführreihenfolge: Raid, Party)|r",
        stay =
            "Stay\n" ..
            "|cffffffffMit dieser Schaltfläche gibt man den Befehl zum Stehen-Bleiben.\n" ..
            "Dieses Kommando hebt den Passiv-Modus auf, in Kombination sollte Stay zuerst befohlen werden.\n" ..
            "Die Ausführreihenfolge zeigt die Empfänger des Befehls.|r\n" ..
            "\n" ..
            "|cffff0000Linksklicken um Stay auszuführen|r\n" ..
            "|cff999999(Ausführreihenfolge: Raid, Party)|r",
        activity = {
            city = "Stadt\n|cffffffffEr besucht eine Stadt.|r",
            explore = "Erkunden\n|cffffffffEr entdeckt neue Gebiete.|r",
            fish = "Angeln\n|cffffffffEr geht angeln.|r",
            gather = "Sammeln\n|cffffffffEr sammelt Kräuter, Erz oder Leder.|r",
            grind = "Anderswo kämpfen\n|cffffffffEr reist zu Kreaturen seiner Stufe.|r",
            idle = "Etwas anderes\n|cffffffffEr sucht sich etwas Neues.|r",
            inn = "Gasthaus\n|cffffffffEr geht in ein Gasthaus oder Dorf.|r",
            master = "Eigener Weg\n|cffffffffSchickt diesen Bot los, um allein etwas zu tun.|r",
            near = "Hier kämpfen\n|cffffffffEr tötet Kreaturen seiner Stufe in der Nähe.|r",
            quest = "Quests\n|cffffffffEr arbeitet an seinen Quests.|r",
            rest = "Pause\n|cffffffffEr macht eine Pause.|r"
        },
        allbots = {
            maintenanceallbots =
                "Wartung (ALLE BOTS)|cffffffff\n" ..
                "Alle deine Bots (die im Einheitenfenster aufgeführt sind) werden den 'maintenance'-Befehl ausführen.\n" ..
                "Nutze dies, wenn du möchtest, dass jeder Bot seine vollständige Wartungsroutine gleichzeitig durchführt.|r\n" ..
                "\n" ..
                "|cffff0000Betroffen sind alle Bots, die im Einheitenfenster aufgeführt sind.|r\n" ..
                "|cff999999(Ausgeführt von: jedem Bot)|r",
            sellallvendor =
                "Alle verkaufbaren grauen Gegenstände verkaufen (ALLE BOTS)|cffffffff\n" ..
                "Alle deine Bots (die im Einheitenfenster aufgeführt sind) werden alle Gegenstände verkaufen,\n" ..
                "die sicher an den aktuell anvisierten Händler verkauft werden können.\n" ..
                "Geschützte Gegenstände (Schlüssel, Ruhestein usw.) werden niemals verkauft.|r\n" ..
                "\n" ..
                "|cffff0000Betroffen sind alle Bots, die im Einheitenfenster aufgeführt sind.|r\n" ..
                "|cff999999(Ausgeführt von: jedem Bot)|r"
        },
        ask = {
            auction = "Auktionen\n|cffffffffWas er im Auktionshaus verkauft.|r",
            aura = "Effekte\n|cffffffffAlle Stärkungs- und Schwächungszauber mit Restzeit.|r",
            emblems = "Embleme\n|cffffffffWie viele er hat.|r",
            mail = "Post\n|cffffffffWas in seinem Briefkasten liegt.|r",
            master = "Fragen\n|cffffffffDer Bot antwortet im Chat.|r",
            reputation = "Ruf\n|cffffffffBei allen Fraktionen.|r",
            skill = "Fertigkeiten\n|cffffffffSeine Berufe und Waffen.|r",
            where = "Wo bist du?\n|cffffffffSein Ort und was er tut.|r"
        },
        attack = {
            dps =
                "DPS-Attack\n" ..
                "|cffffffffMit diesem Kommando befiehlt man der DPS anzugreifen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um DPS-Attack auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            healer =
                "Healer-Attack\n" ..
                "|cffffffffMit diesem Kommando befiehlt man den Heilern anzugreifen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Healer-Attack auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            master = "Attack-Control\n|cffffffffAlle, oder nur eine Rolle.|r",
            melee =
                "Melee-Attack\n" ..
                "|cffffffffMit diesem Kommando befiehlt man den Nahkämpfern anzugreifen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Melee-Attack auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            pull = "Pullen\n|cffffffffEin Tank zieht dein Ziel.|r",
            ranged =
                "Ranged-Attack\n" ..
                "|cffffffffMit diesem Kommando befiehlt man den Fernkämpfern anzugreifen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Ranged-Attack auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            tank =
                "Tank-Attack\n" ..
                "|cffffffffMit diesem Kommando befiehlt man dem Tank anzugreifen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank-Attack auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r"
        },
        creator = {
            deathknight =
                "Todesritter-Erstellen\n" ..
                "|cffffffffDieser Button erstellt einen Todesritter-Bot.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um einen mit zufälligem Geschlecht zu erstellen|r",
            druid =
                "Druide-Erstellen\n" ..
                "|cffffffffDieser Button erstellt einen Druiden-Bot.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um einen mit zufälligem Geschlecht zu erstellen|r",
            genderfemale =
                "Erstellt eine weibliche Begleiterin.\n" ..
                "|cffffffffAnmutig, tödlich und niemals zu unterschätzen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick zum Erstellen|r\n" ..
                "|cff999999(Ausführungsreihenfolge: System)|r",
            gendermale =
                "Erstellt einen männlichen Begleiter.\n" ..
                "|cffffffffStark, mutig und immer bereit für den Kampf... oder ein Bier.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick zum Erstellen|r\n" ..
                "|cff999999(Ausführungsreihenfolge: System)|r",
            hunter =
                "Jäger-Erstellen\n" ..
                "|cffffffffDieser Button erstellt einen Jäger-Bot.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um einen mit zufälligem Geschlecht zu erstellen|r",
            init =
                "Auto-Initialisiern\n" ..
                "|cffffffffDiese Schaltfläche initialisiert ein(e) Ziel, Raid oder Party automatisch.\n" ..
                "Es gibt 2 Limitationen, damit keine Ausrüstung überschrieben wird:\n" ..
                "- es funktioniert nicht mit Bots auf dem Playerbot-Roster.\n" ..
                "- es funktioniert nicht mit Bots auf dem Gilden-Roster.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um ein Ziel zu initialisieren|r\n" ..
                "|cff999999(Ausführreihenfolge: Ziel)|r",
            initgroup =
                "Auto-Initialisieren: Gruppe\n" ..
                "|cffffffffDiese Schaltfläche initialisiert ein(e) Ziel, Raid oder Party automatisch.\n" ..
                "Es gibt 2 Limitationen, damit keine Ausrüstung überschrieben wird:\n" ..
                "- es funktioniert nicht mit Bots auf dem Playerbot-Roster.\n" ..
                "- es funktioniert nicht mit Bots auf dem Gilden-Roster.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um eine Gruppe zu initialisieren|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            initquestion = "Den Bots deiner Gruppe neue Ausrüstung geben?",
            inspect =
                "Ziel betrachten\n" ..
                "|cffffffffDiese Schaltfläche öffnet ein Dialog-Fenster in dem man sein Ziel betrachten kann.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um das Ziel zu betrachten|r\n" ..
                "|cff999999(Ausführreihenfolge: Ziel)|r",
            mage =
                "Magier-Erstellen\n" ..
                "|cffffffffDieser Button erstellt einen Magier-Bot.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um einen mit zufälligem Geschlecht zu erstellen|r",
            master =
                "Ersteller-Kontrolle\n" ..
                "|cffffffffMit dieser Kontrolle kannst du Bots nach Klasse erstellen.\n" ..
                "Die Standardgrenze beträgt 40 Bots pro Account.\n" ..
                "Es gibt keinen Befehl, um sie nach der Erstellung zu löschen.\n" ..
                "Füge sie deshalb deiner Freundesliste hinzu, um sie wiederverwenden zu können.|r",
            paladin =
                "Paladin-Erstellen\n" ..
                "|cffffffffDieser Button erstellt einen Paladin-Bot.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um einen mit zufälligem Geschlecht zu erstellen|r",
            priest =
                "Priester-Erstellen\n" ..
                "|cffffffffDieser Button erstellt einen Priester-Bot.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um einen mit zufälligem Geschlecht zu erstellen|r",
            rogue =
                "Schurke-Erstellen\n" ..
                "|cffffffffDieser Button erstellt einen Schurken-Bot.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um einen mit zufälligem Geschlecht zu erstellen|r",
            shaman =
                "Schamane-Erstellen\n" ..
                "|cffffffffDieser Button erstellt einen Schamanen-Bot.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um einen mit zufälligem Geschlecht zu erstellen|r",
            warlock =
                "Hexenmeister-Erstellen\n" ..
                "|cffffffffDieser Button erstellt einen Hexenmeister-Bot.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um einen mit zufälligem Geschlecht zu erstellen|r",
            warrior =
                "Krieger-Erstellen\n" ..
                "|cffffffffDieser Button erstellt einen Krieger-Bot.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um einen mit zufälligem Geschlecht zu erstellen|r"
        },
        deathknight = {
            runeforge = "Rune\n|cffffffffSetzt eine Rune auf seine Waffe. Eine Runenschmiede muss in der Nähe sein.|r",
            tankAssist =
                "Tank-Assist|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Assist-Strategie.\n" ..
                "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank-Assist ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            dps = {
                dpsAoe =
                    "DPS-AOE|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-AOE-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-AOE ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                dpsAssist =
                    "DPS-Assist|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-Assist-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Assist ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                frostAoe =
                    "FROST-AOE|cffffffff\n" ..
                    "Aktiviert die Frost-AOE-Strategie.\n" ..
                    "Frost-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann aktiv sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Aktivieren/Deaktivieren von Frost-AOE|r\n" ..
                    "|cf9999999(Ausführungsreihenfolge: Bot)|r",
                master = "DPS-Control|cffffffff\nMit dieser Steuereinheit legt man die generelle DPS-Strategie fest.|r",
                unholyAoe =
                    "UNHEILIG-AOE|cffffffff\n" ..
                    "Aktiviert die Unheilig-AOE-Strategie.\n" ..
                    "Unheilig-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann aktiv sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Aktivieren/Deaktivieren von Unheilig-AOE|r\n" ..
                    "|cf9999999(Ausführungsreihenfolge: Bot)|r"
            },
            presence = {
                blood =
                    "Blutige-Präsenz|cffffffff\n" ..
                    "Diese Option aktiviert die Blutige-Präsenz.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um die Blutige-Präsenz zu aktivieren|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                frost =
                    "Eisige-Präsenz|cffffffff\n" ..
                    "Diese Option aktiviert die Eisige-Präsenz.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um die Eisige-Präsenz zu aktivieren|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                master =
                    "Präsenz-Control|cffffffff\n" ..
                    "Diese Steuereinheit erlaubt es die Präsenz auszuwählen, zu aktivieren oder deaktivieren.|r",
                unholy =
                    "Unheilige-Präsenz|cffffffff\n" ..
                    "Diese Option aktiviert die Unheilige-Präsenz.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um die Unheilige-Präsenz zu aktivieren|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r"
            }
        },
        drink = {
            group =
                "Group-Drink\n" ..
                "|cffffffffMit diesem Kommando befiehlt man der Gruppe etwas zu trinken.\n" ..
                "Die Ausführreihenfolge zeigt die Empfänger des Befehls.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Group-Drink auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r"
        },
        druid = {
            buff =
                "Buff|cffffffff\n" ..
                "Diese Strategie erlaubt dem Druiden die Gruppe zu buffen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Buffs ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            heal =
                "Heal|cffffffff\n" ..
                "Diese Strategie macht den Druiden zum Heiler.\n" ..
                "Bär, Katze, Zauberer und Heiler schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Heal ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            tank =
                "Tank|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Strategie.\n" ..
                "Der Druide kann diese Strategie nur als Bär verwenden.\n" ..
                "Bär, Katze, Zauberer und Heiler schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            tankAssist =
                "Tank-Assist|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Assist-Strategie.\n" ..
                "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank-Assist ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            dps = {
                dpsAoe =
                    "DPS-AOE|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-AOE-Strategie.\n" ..
                    "Der Druide kann diese Strategie nur als Katze oder Zauberer verwenden.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Bär, Katze, Zauberer und Heiler schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-AOE ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                dpsAssist =
                    "DPS-Assist|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-Assist-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Assist ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                healerdps =
                    "Heiler-DPS|cffffffff\n" ..
                    "Aktiviert die hybride Heiler-DPS-Strategie.\n" ..
                    "Verursacht standardmäßig Schaden und heilt bei Bedarf.\n" ..
                    "Schließt Heilen und OffHeal aus.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um Heiler-DPS ein/auszuschalten|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                master = "DPS-Control|cffffffff\nMit dieser Steuereinheit legt man die generelle DPS-Strategie fest.|r",
                offheal =
                    "OffHeal|cffffffff\n" ..
                    "Deaktiviert den DPS-Modus und aktiviert OffHeal,\n" ..
                    "Die Bots konzentrieren sich auf Schaden, heilen aber bei Bedarf.\n" ..
                    "Nur für Wildheits-Druiden.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um OffHeal zu aktivieren oder zu deaktivieren|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r"
            },
            playbook = {
                bear =
                    "Bear|cffffffff\n" ..
                    "Diese Strategie versetzt den Druiden in die Bären-Gestalt.\n" ..
                    "Bär, Katze, Zauberer und Heiler schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Bear ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                caster =
                    "Caster|cffffffff\n" ..
                    "Diese Strategie macht den Druiden zum Zauberer.\n" ..
                    "Bär, Katze, Zauberer und Heiler schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Caster ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                cat =
                    "Cat|cffffffff\n" ..
                    "Diese Strategie versetzt den Druiden in die Katzen-Gestalt.\n" ..
                    "Bär, Katze, Zauberer und Heiler schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Cat ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                master = "Playbook|cffffffff\nIm Playbook findet man die Klassen-typischen Strategien.|r"
            }
        },
        every = {
            aoe = "Flächenangriffe\n|cffffffffDer Bot benutzt Zauber, die mehrere Gegner treffen.|r",
            autogear =
                "Auto-Ausrüstung|cffffffff\n" ..
                "Rüstet diesen Bot automatisch aus basierend auf\n" ..
                "deinen AutoGear-Grenzen (Qualität / GearScore).|r\n" ..
                "\n" ..
                "|cffff0000Linksklick zum Starten der Auto-Ausrüstung|r\n" ..
                "|cff999999(Ausführungsreihenfolge: Bot)|r",
            autogearpopup = "Autogear auf %s starten?",
            favorite =
                "Favorit|cffffffff\n" ..
                "Diesen Bot zu deinen Favoriten hinzufügen oder daraus entfernen (pro Charakter gespeichert).|r\n" ..
                "\n" ..
                "|cffff0000Linksklick zum Umschalten|r\n" ..
                "|cff999999(Ausgeführt von: System)|r",
            food =
                "Food|cffffffff\n" ..
                "Diese Schaltfläche aktiviert oder deaktiviert die Food-Strategie.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Food ein- oder auszuschalten|r\n" ..
                "|cff999999(Execution-Order: Bot)|r",
            gather =
                "Sammeln|cffffffff\n" ..
                "Diese Schaltfläche aktiviert oder deaktiviert die Sammel-Strategie.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Sammeln ein- oder auszuschalten|r\n" ..
                "|cff999999(Execution-Order: Bot)|r",
            inventory =
                "Inventar|cffffffff\n" ..
                "Diese Schaltfläche öffnet oder schließt das Inventar des Bots.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um das Inventar zu öffnen oder schließen|r\n" ..
                "|cff999999(Execution-Order: Bot)|r",
            leader = "Leitung\n|cffffffffDer Bot gibt dir die Leitung der Gruppe.|r",
            load = "Verhalten laden\n|cffffffffHolt die Strategien eines Namens zurück.|r",
            loot =
                "Loot|cffffffff\n" ..
                "Diese Schaltfläche aktiviert oder deaktiviert die Loot-Strategie.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Loot ein- oder auszuschalten|r\n" ..
                "|cff999999(Execution-Order: Bot)|r",
            maintenance =
                "Wartung|cffffffff\n" ..
                "Aktiviere den Bot, um alle verfügbaren Zauber und Fertigkeiten zu erlernen,\n" ..
                "Verbrauchsgüter aufzufüllen, Ausrüstung zu verzaubern und zu reparieren.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um die Wartung zu starten|r\n" ..
                "|cff999999(Ausführungsreihenfolge: Bot)|r",
            misc =
                "Sonstiges|cffffffff\n" ..
                "Öffnet das Menü für verschiedene Aktionen.\n" ..
                "Enthält: Wipe, Autogear usw.|r",
            pvparenapoints = "Arena Points",
            pvptitle = "MultiBot PvP Panel",
            save = "Verhalten speichern\n|cffffffffMerkt sich alle Strategien unter einem Namen.|r",
            saveName = "Name",
            settalent =
                "Talente auswählen|cffffffff\n" ..
                "Zeigt ein Menü der verfügbaren Spezialisierungen (PvE/PvP) für den ausgewählten Bot an.\n" ..
                "Die sekundäre Spezialisierung wird auf Stufe 40 freigeschaltet.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um den Talentvorlagen-Selektor des Bots ein-/auszublenden|r\n" ..
                "|cff999999(Ausführungsreihenfolge: Bot)|r",
            spellbook =
                "Zauberbuch|cffffffff\n" ..
                "Diese Schaltfläche öffnet oder schließt das Zauberbuch des Bots.\n" ..
                "Linksklicken um einen Zauber direkt zu verwenden.\n" ..
                "Rechtsklicken um einen Zauber als Macro in die Hotbars zu legen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um das Zauberbuch zu öffnen oder schließen|r\n" ..
                "|cff999999(Execution-Order: Bot)|r",
            summon =
                "Summon|cffffffff\n" ..
                "Diese Schaltfläche beschwört den Bot an deine Position.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um den Bot zu beschwören|r\n" ..
                "|cff999999(Execution-Order: Bot)|r",
            talent =
                "Talente|cffffffff\n" ..
                "Diese Schaltfläche öffnet oder schließt die Talente des Bots.\n" ..
                "Die Talente öffnen zeitverzögert, damit das System die Punkte laden kann.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um das Talente zu öffnen oder schließen|r\n" ..
                "|cff999999(Execution-Order: Bot)|r",
            uninvite =
                "Uninvite|cffffffff\n" ..
                "Diese Schaltfläche entfernt den Bot aus der Gruppe.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um den Bot zu entfernen|r\n" ..
                "|cff999999(Execution-Order: Bot)|r",
            wipe =
                "Wipe|cffffffff\n" ..
                "Setzt den Bot vollständig zurück, indem er getötet und wiederbelebt wird,\n" ..
                "nützlich zum Zurücksetzen seines Zustands (Position, Gesundheit, Mana usw.).|r\n" ..
                "\n" ..
                "|cffff0000Linksklick: sendet den Wipe-Befehl an den ausgewählten Bot|r\n" ..
                "|cff999999(Ausführungsreihenfolge: Bot)|r"
        },
        fight = {
            avoid = "Raus aus dem Feuer\n|cffffffffVerlässt gefährliche Stellen am Boden.|r",
            boost = "Starke Zauber\n|cffffffffBenutzt Zauber mit langer Abklingzeit.|r",
            control = "Kontrolle\n|cffffffffBenutzt Zauber wie Verwandlung.|r",
            focus = "Ein Gegner\n|cffffffffKeine Zauber, die andere treffen.|r",
            mana = "Mana sparen\n|cffffffffVerbraucht weniger Mana.|r",
            mark = "Gegner markieren\n|cffffffffSetzt Symbole über Gegner.|r",
            master = "Im Kampf\n|cffffffffWie dieser Bot kämpft.|r",
            potions = "Tränke\n|cffffffffTrinkt Tränke im Kampf.|r",
            racials = "Volksfähigkeiten\n|cffffffffBenutzt die Zauber seines Volkes.|r",
            threat = "Vorsichtig\n|cffffffffNimmt dem Tank den Gegner nicht weg.|r",
            wait = "Erst warten\n|cffffffffGibt dem Tank einige Sekunden.|r"
        },
        flee = {
            dps =
                "DPS-Flee\n" ..
                "|cffffffffMit diesem Kommando befiehlt man der DPS zu flüchten.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um DPS-Flee auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            healer =
                "Healer-Flee\n" ..
                "|cffffffffMit diesem Kommando befiehlt man den Heilern zu flüchten.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Healer-Flee auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            master = "Flee-Control\n|cffffffffMit dieser Steuereinheit befiehlt man die Flucht.|r",
            melee =
                "Melee-Flee\n" ..
                "|cffffffffMit diesem Kommando befiehlt man den Nahkämpfern zu flüchten.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Melee-Flee auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            ranged =
                "Ranged-Flee\n" ..
                "|cffffffffMit diesem Kommando befiehlt man den Fernkämpfern zu flüchten.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Ranged-Flee auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            tank =
                "Tank-Flee\n" ..
                "|cffffffffMit diesem Kommando befiehlt man den Tank zu flüchten.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank-Flee auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            target =
                "Target-Flee\n" ..
                "|cffffffffMit diesem Kommando befiehlt man dem Ziel zu flüchten.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Target-Flee auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r"
        },
        format = {
            arrow =
                "Arrow-Formation\n" ..
                "|cffffffffDie Bots stellen sich in einer Pfeil-Formation auf.\n" ..
                "Die Blickrichtung der Bots entspricht der deinigen.\n" ..
                "\n" ..
                "1. Reihe Tanks\n" ..
                "2. Reihe Nahkämpfer\n" ..
                "3. Reihe Fernkämpfer\n" ..
                "4. Reihe Heiler|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Arrow-Formation auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            chaos =
                "Chaos-Formation\n" ..
                "|cffffffffJeder Bots folgt dir nach eigenem Ermessen.\n" ..
                "Sie stellen sich völlig chaotisch auf.\n" ..
                "Die Blickrichtung ist vollkommen willkürlich.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Chaos-Formation auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            circle =
                "Circle-Formation\n" ..
                "|cffffffffDie Bots stellen sich in einem Kreis um dich herum auf.\n" ..
                "Die Blickrichtung der Bots ist nach außen gereichtet.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Circle-Formation auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            line =
                "Line-Formation\n" ..
                "|cffffffffDie Bots stellen sich links und rechts von dir in einer Linie auf.\n" ..
                "Die Blickrichtung der Bots entspricht der deinigen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Line-Formation auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            master =
                "Formation-Control\n" ..
                "|cffffffffMit dieser Steuereinheit kann man die Formation der Bots zu ändern.|r",
            melee =
                "Melee-Formation\n" ..
                "|cffffffffDie Bots stellen sich für den Nahkampf auf.\n" ..
                "Die Blickrichtung der Bots entspricht der deinigen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Melee-Formation auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            near =
                "Near-Formation\n" ..
                "|cffffffffDie Bots stellen sich dicht nebeneinander auf.\n" ..
                "Die Blickrichtung der Bots entspricht der deinigen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Near-Formation auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            queue =
                "Queue-Formation\n" ..
                "|cffffffffDie Bots stellen sich in einer defensiven Formation auf.\n" ..
                "Die Blickrichtung der Bots entspricht der deinigen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Queue-Formation auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            shield =
                "Shield-Formation\n" ..
                "|cffffffffDie Bots stellen sich vor und neben dir auf.\n" ..
                "Die Blickrichtung der Bots entspricht der deinigen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Shield-Formation auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            spread = "Verteilen\n|cffffffffDie Bots halten 8 Meter Abstand zueinander.|r",
            together = "Zusammen\n|cffffffffDie Bots halten keinen Abstand mehr.|r"
        },
        gear = {
            autogear = "Autogear (alle Bots)\n|cffffffffJeder Bot bekommt bessere Ausrüstung.|r",
            learn = "Lernen\n|cffffffffDie Bots lernen bei dem Lehrer, den du anvisierst.|r",
            master = "Ausrüstung\n|cffffffffBefehle an alle Bots der Gruppe zu ihrer Ausrüstung.|r",
            repair = "Reparieren\n|cffffffffDie Bots reparieren bei einem Schmied in der Nähe.|r",
            upgrade = "Bestes anlegen\n|cffffffffDie Bots legen bessere Gegenstände aus ihren Taschen an.|r"
        },
        group = {
            enter = "Einsteigen\n|cffffffffDie Bots steigen in ein Fahrzeug in der Nähe.|r",
            group =
                "Gruppenaktionen-Auswahl\n" ..
                "|cffffffffÖffnet ein Untermenü mit den folgenden Gruppenaktionen:\n" ..
                "Trinken, Freilassen, Wiederbeleben.|r",
            leave = "Aussteigen\n|cffffffffDie Bots steigen aus.|r",
            rebuff = "Stärkungszauber\n|cffffffffDie Bots erneuern alle Stärkungszauber.|r"
        },
        healFirst = {
            add = "Nur mein Ziel heilen\n|cffffffffSetzt dein Ziel auf die Liste. Der Bot heilt niemand anderen.|r",
            clear = "Alle heilen\n|cffffffffLeert die Liste.|r",
            master = "Nur heilen\n|cffffffffDie Einzigen, die dieser Bot heilt.|r"
        },
        hunter = {
            tankAssist =
                "Tank-Assist|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Assist-Strategie.\n" ..
                "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank-Assist ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            trapweave =
                "Fallenweben|cffffffff\n" ..
                "Aktiviert Fallenweben im Nahkampf: Der Jäger geht kurz in den Nahkampf, um Fallen sicher zu platzieren.\n" ..
                "Funktioniert mit allen DPS-Modi; nicht exklusiv zu Assist/Tank-Assist.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick zum Aktivieren/Deaktivieren von Fallenweben|r\n" ..
                "|cff999999(Ausführungsreihenfolge: Bot)|r",
            caspect = {
                bdps =
                    "DPS-Buff|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den DPS-Buff während des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Buff zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                bspeed =
                    "Speed-Buff|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die Speed-Buffs während des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Speed-Buff zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                master =
                    "Combat-Buff|cffffffff\n" ..
                    "Diese Steuereinheit erlaubt es die Combat-Buffs auszuwählen, zu aktivieren oder deaktivieren.|r",
                rnature =
                    "Resist-Nature-Buff|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die Resist-Nature-Buffs während des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Resist-Nature-Buff zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r"
            },
            dps = {
                dpsAoe =
                    "DPS-AOE|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-AOE-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-AOE ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                dpsAssist =
                    "DPS-Assist|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-Assist-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Assist ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                master = "DPS-Control|cffffffff\nMit dieser Steuereinheit legt man die generelle DPS-Strategie fest.|r"
            },
            naspect = {
                bdps =
                    "DPS-Buff|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den DPS-Buff außerhalb des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Buff zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                bspeed =
                    "Speed-Buff|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die Speed-Buffs außerhalb des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Speed-Buff zu aktiviernn|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                master =
                    "Non-Combat-Buff|cffffffff\n" ..
                    "Diese Steuereinheit erlaubt es die Non-Combat-Buffs auszuwählen, zu aktivieren oder deaktivieren.|r",
                rnature =
                    "Resist-Nature-Buff|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die Resist-Nature-Buffs außerhalb des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Resist-Nature-Buff zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r"
            },
            pet = {
                abandon =
                    "Begleiter verstoßen\n" ..
                    "|cffffffffMit diesem Befehl könnt ihr euren Begleiter verstoßen.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um zu verstoßen|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                aggressive = "Aggressiv",
                attack = "Angreifen",
                curstance = "Aktuelle Haltung des Begleiters?",
                defensive = "Defensiv",
                family =
                    "Zufälliger Begleiter nach |cff00ff00FAMILIE|r\n" ..
                    "|cffffffffWähle eine Tierfamilie, um ein zufälliges Tier dieses Typs zu rufen.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um eine Familie auszuwählen|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                follow = "Folgen",
                id =
                    "Rufe ein Tier nach |cff00ff00DB-ID|r\n" ..
                    "|cffffffffNutze die Datenbank-ID einer Kreatur, um sie direkt zu rufen.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um eine ID einzugeben|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                master =
                    "Tierbefehle|cffffffff\n" ..
                    "Öffnet eine Leiste mit mehreren Optionen zum Herbeirufen von Begleitern.|r",
                name =
                    "Rufe ein Tier nach |cff00ff00seinem Namen|r\n" ..
                    "|cffffffffÖffnet eine Liste verfügbarer Begleiter – klicke auf einen Namen, um ihn zu rufen.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um die Liste zu öffnen|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                passive = "Passiv",
                rename =
                    "Benenne deinen aktuellen Begleiter um\n" ..
                    "|cffffffffÖffnet ein Eingabefeld, um deinem aktiven Tier einen neuen Namen zu geben.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um umzubenennen|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                stances = "Haltungsbefehle\n|cffffffffÖffnet das Haltungsmenü des Begleiters.|r",
                stay = "Bleiben"
            }
        },
        icons = {
            change = "|cffff0000Rechtsklick: Eigenen Text schreiben|r",
            master =
                "Schlachtzugssymbole\n" ..
                "|cffffffffJedes Symbol hat einen Text für deine Gruppe, etwa einen Befehl für die Bots.|r",
            question = "Was sagt ICON der Gruppe?",
            use = "|cffff0000Linksklick: Setzt es auf dein Ziel und sagt der Gruppe:|r"
        },
        inventory = {
            bank = "Bank\n|cffffffffLegt den Gegenstand in seine Bank. Eine Bank muss in der Nähe sein.|r",
            drop =
                "Items zerstören|cffffffff\n" ..
                "Diese Schaltfläche aktiviert den Zerstör-Modus des Inventars.\n" ..
                "Aus Sicherheitsgründen zerstören Bots keine:\n" ..
                "- Items mit einer Qualität von Episch oder besser\n" ..
                "- Items mit 'Schlüssel' in ihrem Namen\n" ..
                "- den Ruhestein|r\n" ..
                "\n" ..
                "|cffff0000Linktsklicken um Zerstören zu aktivieren|r\n" ..
                "|cff999999(Ausführreihenfolge: Bot)|r",
            equip =
                "Items ausrüsten|cffffffff\n" ..
                "Diese Schaltfläche aktiviert den Ausrüst-Modus des Inventars.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Ausrüsten zu aktivieren|r\n" ..
                "|cff999999(Ausführreihenfolge: Bot)|r",
            keep = "Behalten\n|cffffffffDer Bot verkauft diesen Gegenstand nie.|r",
            open =
                "Items öffnen|cffffffff\n" ..
                "Diese Schaltfläche öffnet die erste auffindbare Beute-Tasche im Inventar.\n" ..
                "Der Inhalt wird automatisch in das Inventar gelegt.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um eine Beute-Tasche zu öffnen|r\n" ..
                "|cff999999(Ausführreihenfolge-Order: Bot)|r",
            sell =
                "Items verkaufen|cffffffff\n" ..
                "Diese Schaltfläche aktiviert den Verkaufs-Modus des Inventars.\n" ..
                "Man muss einen Händler als Ziel ausgewählt haben.\n" ..
                "Aus Sicherheitsgründen verkaufen Bots keine:\n" ..
                "- Items mit 'Schlüssel' in ihrem Namen\n" ..
                "- Items wie den Ruhestein|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Verkauf zu aktiviern|r\n" ..
                "|cff999999(Ausführreihenfolge: Bot)|r",
            sellgrey =
                "Alles Graue verkaufen|cffffffff\n" ..
                "Der Bot verkauft alle Gegenstände von minderwertiger Qualität (grau) beim ausgewählten Händler.\n" ..
                "Stelle sicher, dass du einen Händler ausgewählt hast und der Bot in Reichweite ist.|r\n" ..
                "\n" ..
                "|cffff0000Betrifft nur den Bot, dessen Inventar geöffnet ist.|r\n" ..
                "|cff999999(Ausführungsreihenfolge: Bot)|r",
            sellvendor =
                "Alles verkaufen, was verkaufbar ist|cffffffff\n" ..
                "Der Bot verkauft alle verkaufbaren Gegenstände bei diesem Händler.\n" ..
                "Geschützte Gegenstände (Schlüssel, Ruhestein usw.) werden niemals verkauft.|r\n" ..
                "\n" ..
                "|cffff0000Betrifft nur den Bot, dessen Inventar geöffnet ist.|r\n" ..
                "|cff999999(Ausführungsreihenfolge: Bot)|r",
            trade =
                "Items tauschen|cffffffff\n" ..
                "Diese Schaltfläche aktiviert den Tausch-Modus des Inventars.\n" ..
                "Den Inspekt-Frame muss man manuell schließen.\n" ..
                "Es gibt kein LUA-Befehl dafür.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tasuchen zu aktivieren|r\n" ..
                "|cff999999(Ausführreihenfolge: Bot)|r",
            use =
                "Items benutzen|cffffffff\n" ..
                "Diese Schaltfläche aktiviert den Benutzen-Modus des Inventars.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Benutzen zu aktivieren|r\n" ..
                "|cff999999(Ausführreihenfolge: Bot)|r"
        },
        loot = {
            all = "Alle Beute\n|cffffffffAlles nehmen.|r",
            auto = "Frei würfeln\n|cffffffffJeder Bot entscheidet bei den offenen Würfen selbst.|r",
            gray = "Auch graue Beute\n|cffffffffAuch graue Gegenstände nehmen.|r",
            greed = "Gier würfeln\n|cffffffffFür die offenen Würfe.|r",
            master =
                "Beute\n" ..
                "|cffffffffWas die Bots aufheben und wie sie würfeln. Für den anvisierten Bot oder die ganze Gruppe.|r",
            need = "Bedarf würfeln\n|cffffffffFür die offenen Würfe.|r",
            normal = "Nützliche Beute\n|cffffffffNehmen, was sie brauchen oder verkaufen können.|r",
            now = "Jetzt plündern\n|cffffffffJetzt alles um sie herum nehmen.|r",
            pass = "Passen\n|cffffffffFür die offenen Würfe.|r",
            quest = "Questbeute\n|cffffffffNur Dinge für Quests nehmen.|r",
            skill = "Materialien\n|cffffffffNur Dinge für Berufe nehmen.|r"
        },
        mage = {
            tankAssist =
                "Tank-Assist|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Assist-Strategie.\n" ..
                "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank-Assist ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            buff = {
                bdps =
                    "DPS-Buff|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den DPS-Buff.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Buff zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                bmana =
                    "Mana-Buff|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Mana-Buff.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Mana-Buff zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                master =
                    "Buff-Control|cffffffff\n" ..
                    "Diese Steuereinheit erlaubt es die Buffs auszuwählen, zu aktivieren oder deaktivieren.|r"
            },
            dps = {
                dpsAoe =
                    "DPS-AOE|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-AOE-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-AOE ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                dpsAssist =
                    "DPS-Assist|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-Assist-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Assist ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                master = "DPS-Control|cffffffff\nMit dieser Steuereinheit legt man die generelle DPS-Strategie fest.|r"
            },
            playbook = {
                arcane =
                    "Arcane-Magie|cffffffff\n" ..
                    "Diese Strategie erlaubt dem Magier Arcane-Magie während des Kampfes einzustezen.\n" ..
                    "Arcane-, Frost- and Feuer-Magie schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Arcane-Magie ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                fire =
                    "Feuer-Magie|cffffffff\n" ..
                    "Diese Strategie erlaubt dem Magier Feuer-Magie während des Kampfes einzustezen.\n" ..
                    "Arcane-, Frost- and Feuer-Magie schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Feuer-Magie ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                firestarter =
                    "Firestarter|cffffffff\n" ..
                    "Aktiviert die \"Firestarter\"-Taktik für Feuerspielweise (Opener/Sofortzauber).\n" ..
                    "Kann mit deiner aktuellen Spezialisierung und AOE-Einstellungen kombiniert werden.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Aktivieren/Deaktivieren von Firestarter|r\n" ..
                    "|cf9999999(Ausführungsreihenfolge: Bot)|r",
                frost =
                    "Frost-Magie|cffffffff\n" ..
                    "Diese Strategie erlaubt dem Magier Frost-Magie während des Kampfes einzustezen.\n" ..
                    "Arcane-, Frost- and Feuer-Magie schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Frost-Magie ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                frostfire =
                    "Frostfire|cffffffff\n" ..
                    "Aktiviert die Frostfire-Einzelziel-Kampfstrategie.\n" ..
                    "Arkan, Frost, Feuer und Frostfire schließen sich gegenseitig aus.\n" ..
                    "Nur eine Spezialisierung kann aktiv sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Aktivieren/Deaktivieren von Frostfire|r\n" ..
                    "|cf9999999(Ausführungsreihenfolge: Bot)|r",
                master = "Playbook|cffffffff\nIm Playbook findet man die Klassen-typischen Strategien.|r"
            }
        },
        main = {
            action =
                "Reset-Action\n" ..
                "|cffffffffDiese Schaltfläche bricht die aktuelle Aktion der Bots ab.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Aktion abzubrechen|r\n" ..
                "|cff999999(Ausführreihenfolge: Ziel, Raid, Party)|r",
            coords =
                "Reset-Coords\n" ..
                "|cffffffffSetzt die Koordinaten der folgenden Erweiterungen zurück:\n" ..
                "MultiBar, Inventar, Zauberbuch, Itemus, Iconos und Reward-Selector|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Koordinaten zurückzusetzen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            master =
                "Main-Control\n" ..
                "|cffffffffIn dieser Steuereinheit findet man die Auto-Schalter und Reset-Kommandos.|r\n" ..
                "|cffff0000Mit der rechten Maustaste ziehen: Verschiebt die Leiste|r",
            options =
                "Optionen\n" ..
                "|cffffffffDie Sprache, die Größe der Leiste, was das Add-on von selbst tut, und wie schnell es sendet.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick zum Öffnen oder Schließen des Optionsfensters|r\n" ..
                "|cff999999(Ausführungsreihenfolge: Interface)|r",
            raidus =
                "Raidus-Switch\n" ..
                "|cffffffffDieser Schalter öffnet oder schließt den Raid-Composer.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Raid-Composer zu öffnen oder zu schließen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            release =
                "Auto-Release\n" ..
                "|cffffffffDiese Erweiterung erkennt wenn ein Bot stirbt.\n" ..
                "Tote Bots werden automatisch freigelassen und herbeigerufen.\n" ..
                "Dadurch werden die Bots innerhalb von Sekunden wiederbelebt.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Auto-Release ein- oder auszuschalten|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            reset =
                "Reset-Bots\n" ..
                "|cffffffffDiese Schaltfläche setzt die künstliche Intelligenz der Bots zurück.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die künstliche Intelligenz zurückzusetzen|r\n" ..
                "|cff999999(Ausführreihenfolge: Ziel, Raid, Party)|r",
            reward =
                "Reward-Selector\n" ..
                "|cffffffffDiese Erweiterung visualisiert die Auswahl von Belohnungen.\n" ..
                "Mein Rat ist, zuerest die Belohnung für den eigenen Character auszuwählen.\n" ..
                "Dann hat man keine Probleme beim Betrachten der Bots.|r\n" ..
                "\n" ..
                "Wichtig:\n" ..
                "Sobald der eigene Character eine Quest beendet hat, müssen auch alle Bots die Quest beenden.\n" ..
                "Also brecht nicht den Reward-Selector ab sobald der eigene Character seine Belohnung hat.\n" ..
                "\n" ..
                "|cffffffffMod-Playerbot-Konfiguration:\n" ..
                "- (muss) Playerbots.AutoPickReward = no\n" ..
                "- (sollte) Playerbots.SyncQuest.WithPlayer = 1|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Reward-Selector ein- oder auszuschalten|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            rtsc =
                "RTSC-Switch\n" ..
                "|cffffffffDieser Schalter aktiviert oder deaktiviert die RTSC-Control.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die RTSC-Control ein- oder auszuschalten|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            stats =
                "Auto-Stats\n" ..
                "|cffffffffDiese Erweiterung visualisiert die Werte vom Stats-Kommando.\n" ..
                "Die Stats-Werte aktualisieren sich alle 45 Sekunden.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Auto-Stats ein- oder auszuschalten|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r"
        },
        mode = {
            free = "Frei\n|cffffffffDie Bots gehen ihren eigenen Weg, bis du etwas anderes sagst.|r",
            grind =
                "Grind-Modus\n" ..
                "|cffffffffIm Grind-Modus greifen Einheiten eigenständig Gegner an.\n" ..
                "Dieser Modus ermöglicht ein eigenständiges Level deiner Einheiten.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um den Grind-Modus auszuwählen und auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            guard = "Bewachen\n|cffffffffDie Bots bewachen diesen Ort und kommen nach einem Kampf zurück.|r",
            master =
                "Befehle\n" ..
                "|cffffffffWas die Bots bis zum nächsten Befehl tun. Im Menü hat der letzte einen Rahmen.|r",
            passive =
                "Passiv-Modus\n" ..
                "|cffffffffIm Passiv-Modus greifen Einheiten keinen Gegner an.\n" ..
                "Dieser Modus verhindert, dass der Tank in die Gegner läuft während ihr welche anlockt.\n" ..
                "Das Stay-Kommando hebt Passiv-Modus auf, in Kombination sollte Stay zuerst befohlen werden.\n" ..
                "Das Follow-Kommando hebt den Passiv-Modus auf, in Kombination sollte Follow zuerst befohlen werden.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um den Passiv-Modus auszuwählen und auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            wander = "Schlendern\n|cffffffffDie Bots folgen dir locker, wie echte Spieler.|r"
        },
        move = {
            builds = "Rechtsklick, um die Talentvorlagen zu verschieben",
            inventory = "Rechtskicken und halten um das Inventar zu bewegen",
            raidus = "Rechtsklicken und halten um das Raidus zu bewegen",
            reward = "Rechtsklicken und halten um den Reward-Selector zu bewegen",
            rtsc = "Rechtsklick, um die Orte zu verschieben",
            spellbook = "Rechtsklicken und halten um das Zauberbuch zu bewegen",
            stats = "Rechtsklicken und halten um die Auto-Stats zu bewegen",
            talent = "Rechtsklicken und halten um die Talente zu bewegen"
        },
        paladin = {
            heal =
                "Heal|cffffffff\n" ..
                "Diese Strategie macht den Paladin zum Heiler.\n" ..
                "Tank, DPS und Heal schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Heal ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            tank =
                "Tank|cffffffff\n" ..
                "Diese Strategie macht den Paladin zum Tank.\n" ..
                "Tank, DPS und Heal schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            tankAssist =
                "Tank-Assist|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Assist-Strategie.\n" ..
                "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank-Assist ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            caura = {
                baoe =
                    "Damage-Aura|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Damage-Aura während des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Damage-Aura zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                barmor =
                    "Armor-Aura|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Armor-Aura während des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Armor-Aura zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                bcast =
                    "Concentration-Aura|cffffffff\n" ..
                    "It enables the Concentration-Aura as Combat-Aura.|r\n" ..
                    "\n" ..
                    "|cffff0000Left-Click to enable Concentration-Aura|r\n" ..
                    "|cff999999(Execution-Order: Bot)|r",
                bspeed =
                    "Speed-Aura|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Speed-Aura während des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Speed-Aura zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                master =
                    "Combat-Aura|cffffffff\n" ..
                    "Diese Steuereinheit erlaubt es die Combat-Aura auszuwählen, zu aktivieren oder deaktivieren.|r",
                rfire =
                    "Fire-Resist-Aura|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Fire-Resist-Aura während des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Fire-Resist-Aura zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                rfrost =
                    "Frost-Resist-Aura|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Frost-Resist-Aura während des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Frost-Resist-Aura zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                rshadow =
                    "Shadow-Resist-Aura|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Shadow-Resist-Aura während des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Shadow-Resist-Aura zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r"
            },
            dps = {
                dps =
                    "DPS|cffffffff\n" ..
                    "Diese Strategie macht den Paladin zum Nahkämpfer.\n" ..
                    "Tank, DPS und Heal schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                dpsAoe =
                    "DPS-AOE|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-AOE-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-AOE ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                dpsAssist =
                    "DPS-Assist|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-Assist-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Assist ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                healerdps =
                    "HealerDps|cffffffff\n" ..
                    "Erlaubt dem Heiler, Schaden zu verursachen, wenn es sicher ist.\n" ..
                    "Der Bot behält Heilung als höchste Priorität bei und fügt bei geringer Schadensaufnahme DPS ein.\n" ..
                    "Empfohlen für Heiler-Spielweisen (z. B. Heil-Paladin).|r\n" ..
                    "\n" ..
                    "|cffff0000Left-Click to enable or disable HealerDps|r\n" ..
                    "|cf9999999(Execution-Order: Bot)|r",
                master = "DPS-Control|cffffffff\nMit dieser Steuereinheit legt man die generelle DPS-Strategie fest.|r",
                offheal =
                    "OffHeal|cffffffff\n" ..
                    "Deaktiviert den DPS-Modus und aktiviert OffHeal,\n" ..
                    "Die Bots konzentrieren sich auf Schaden, heilen aber bei Bedarf.\n" ..
                    "Nur für Paladine.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um OffHeal zu aktivieren oder zu deaktivieren|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r"
            },
            naura = {
                baoe =
                    "Damage-Aura|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Damage-Aura außerhalb des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Damage-Aura zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                barmor =
                    "Armor-Aura|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Armor-Aura außerhalb des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Armor-Aura zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                bcast =
                    "Concentration-Aura|cffffffff\n" ..
                    "It enables the Concentration-Aura as Non-Combat-Aura.|r\n" ..
                    "\n" ..
                    "|cffff0000Left-Click to enable Armor-Aura|r\n" ..
                    "|cff999999(Execution-Order: Bot)|r",
                bspeed =
                    "Speed-Aura|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Speed-Aura außerhalb des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Speed-Aura zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                master =
                    "Non-Combat-Aura|cffffffff\n" ..
                    "Diese Steuereinheit erlaubt es die Non-Combat-Aura auszuwählen, zu aktivieren oder deaktivieren.|r",
                rfire =
                    "Fire-Resist-Aura|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Fire-Resist-Aura außerhalb des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Fire-Resist-Aura zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                rfrost =
                    "Frost-Resist-Aura|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Frost-Resist-Aura außerhalb des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Frost-Resist-Aura zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                rshadow =
                    "Shadow-Resist-Aura|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Shadow-Resist-Aura außerhalb des Kampfes.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Shadow-Resist-Aura zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r"
            },
            seal = {
                bdps =
                    "DPS-Segen|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den DPS-Segen.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Segen zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                bhealth =
                    "Health-Segen|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Health-Segen.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Health-Segen zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                bmana =
                    "Mana-Segen|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Mana-Segen.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Mana-Segen zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                bstats =
                    "Stats-Segen|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert den Stats-Segen.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Stats-Segen zu aktiviern|r\n" ..
                    "|cff999999(Ausführreihenfolge: Bot)|r",
                master =
                    "Segen-Control|cffffffff\n" ..
                    "Diese Steuereinheit erlaubt es die Segen auszuwählen, zu aktivieren oder deaktivieren.|r"
            }
        },
        priest = {
            buff =
                "Buff|cffffffff\n" ..
                "Diese Strategie erlaubt dem Priester die Gruppe zu buffen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Buffs ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            heal =
                "Heal|cffffffff\n" ..
                "Diese Strategie macht den Priester zum Heiler.\n" ..
                "Shadow und Heal schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Heal ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            tankAssist =
                "Tank-Assist|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Assist-Strategie.\n" ..
                "DPS-AOE, DPS-Assist ('Healer-DPS') und Tank-Assist schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank-Assist ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            dps = {
                dpsAoe =
                    "DPS-AOE|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-AOE-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist ('Healer-DPS') und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-AOE ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                dpsAssist =
                    "DPS-Assist|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-Assist-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist ('Healer-DPS') und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Assist ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                master = "DPS-Control|cffffffff\nMit dieser Steuereinheit legt man die generelle DPS-Strategie fest.|r"
            },
            playbook = {
                holydps =
                    "Heilig – DPS|cffffffff\n" ..
                    "Schaltet das Playbook auf Heilig (DPS) um.\n" ..
                    "Heilig–DPS, Schatten und Heilig–Heilung schließen sich gegenseitig aus.\n" ..
                    "Nur eines dieser Playbooks kann aktiv sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um Heilig–DPS zu aktivieren/deaktivieren|r\n" ..
                    "|cf9999999(Ausführungsreihenfolge: Bot)|r",
                holyheal =
                    "Heilig – Heilung|cffffffff\n" ..
                    "Schaltet das Playbook auf Heilig (Heilung) um.\n" ..
                    "Heilig–Heilung, Schatten und Heilig–DPS schließen sich gegenseitig aus.\n" ..
                    "Nur eines dieser Playbooks kann aktiv sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um Heilig–Heilung zu aktivieren/deaktivieren|r\n" ..
                    "|cf9999999(Ausführungsreihenfolge: Bot)|r",
                master = "Playbook|cffffffff\nIm Playbook findet man die Klassen-typischen Strategien.|r",
                rshadow =
                    "Schattenwiderstand|cffffffff\n" ..
                    "Aktiviert die Strategie „Schattenwiderstand“.\n" ..
                    "Diese Option ist kein Playbook und kann mit anderen Playbooks kombiniert werden.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um Schattenwiderstand zu aktivieren/deaktivieren|r\n" ..
                    "|cf9999999(Ausführungsreihenfolge: Bot)|r",
                shadow =
                    "Shadow|cffffffff\n" ..
                    "Diese Strategie erlaubt dem Priester Shadow-Spells während des Kampfes einzustezen.\n" ..
                    "Shadow und Heal schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Shadow ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                shadowAoe =
                    "Shadow-AOE|cffffffff\n" ..
                    "Diese Strategie erlaubt dem Priester Shadow-AOE-Spells während des Kampfes zu verwenden.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Shadow-AOE ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                shadowDebuff =
                    "Shadow-Debuff|cffffffff\n" ..
                    "Diese Strategie erlaubt dem Priester Shadow-Debuffs während des Kampfes zu verwenden.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Shadow-Debuff ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r"
            }
        },
        quests = {
            accept =
                "Quest-Annehmen\n" ..
                "|cffffffffDieser Button befiehlt den Bots, alle Quests vom anvisierten NPC anzunehmen.\n" ..
                "\n" ..
                "|cffff0000Linksklick, um alle Quests anzunehmen|r\n" ..
                "|cff999999(Ausführungsreihenfolge: Schlachtzug, Gruppe)|r",
            allcompleted =
                "Alle Quests\n" ..
                "|cffffffffMit diesem Button kannst du einen Bot oder alle Bots nach der Liste aller Quests fragen.\n" ..
                "\n" ..
                "|cffff0000Linksklick, um den anvisierten Bot oder die ganze Gruppe zu fragen|r",
            alllist = "Alle Quests des/der Bot(s)",
            compheader = "** Abgeschlossene Quests **",
            completed =
                "Abgeschlossene Quests\n" ..
                "|cffffffffMit diesem Button kannst du einen Bot oder alle Bots nach der Liste der abgeschlossenen Quests fragen.\n" ..
                "\n" ..
                "|cffff0000Linksklick, um den anvisierten Bot oder die ganze Gruppe zu fragen|r",
            complist = "Liste der abgeschlossenen Quests des/der Bot(s)",
            gobsearch =
                "Nach GameObject suchen\n" ..
                "|cffffffffDieser Button öffnet ein Fenster, das die nutzbaren GameObjects der Bots anzeigt.\n" ..
                "\n" ..
                "|cffff0000Linksklick zum Öffnen des Fensters|r\n" ..
                "|cff999999(Ausführungsreihenfolge: System)|r",
            gobsfound = "Gefundene GameObjects",
            incompheader = "** Unvollständige Quests **",
            incompleted =
                "Unvollständige Quests\n" ..
                "|cffffffffMit diesem Button kannst du einen Bot oder alle Bots nach der Liste der unvollständigen Quests fragen.\n" ..
                "\n" ..
                "|cffff0000Linksklick, um den anvisierten Bot oder die ganze Gruppe zu fragen|r",
            incomplist = "Aktuelle Quests vom Bot(s)",
            main = "Questmenü öffnen\n|cffffffffDieser Button öffnet das Questmenü.|r",
            master =
                "Quest-Steuerung\n" ..
                "|cffffffffDiese Steuerung zeigt die aktuelle Liste der Quests an.\n" ..
                "Linksklick auf die Seiten, um die Quest mit deinen Bots zu teilen.\n" ..
                "Rechtsklick auf die Seiten, um deine und die Quests deiner Bots aufzugeben.\n" ..
                "Die Ausführungsreihenfolge zeigt den Empfänger der Befehle.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um die Optionen ein-/auszublenden|r\n" ..
                "|cff999999(Ausführungsreihenfolge: System)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklick, um die Optionen zu aktualisieren|r\n" ..
                "|cff999999(Ausführungsreihenfolge: System)|r",
            talk =
                "Mit NPC sprechen\n" ..
                "|cffffffffDieser Button befiehlt den Bots, mit dem ausgewählten NPC zu sprechen, um eine Quest anzunehmen oder abzugeben.\n" ..
                "\n" ..
                "|cffff0000Linksklick zum Ausführen|r\n" ..
                "|cff999999(Ausführungsreihenfolge: Schlachtzug, Gruppe)|r",
            talkerror = "Bitte wähle einen NPC zum Sprechen aus."
        },
        raidus = {
            autobalance =
                "|cffffff00Automatisches Raid-Balancing|r\n" ..
                "|cffffffffOrdnet Bots automatisch in Raid-Gruppen für ein ausgewogeneres Setup.|r\n" ..
                "|cffff0000Linksklick:|r |cffffffffBalancing nach Punktzahl (gesamte Raidstärke).|r\n" ..
                "|cffff0000Rechtsklick:|r |cffffffffErweitertes Tank / Heilung / DPS-Balancing pro Gruppe.|r\n" ..
                "\n" ..
                "|cff999999Verwendet ausgewählte Bots aus der MultiBot-Liste oder alle Bots, wenn keine ausgewählt sind.|r",
            class = "|cffffff00Bots nach Klasse sortieren|r",
            level = "|cffffff00Bots nach Level sortieren|r",
            score = "|cffffff00Bots nach Punktzahl sortieren|r"
        },
        release = {
            group =
                "Group-Release\n" ..
                "|cffffffffMit diesem Kommando geben die toten Bots ihre Geister auf den nächsten Friedhof frei.\n" ..
                "Die Ausführreihenfolge zeigt die Empfänger des Befehls.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Group-Release auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r"
        },
        revive = {
            group =
                "Group-Revive\n" ..
                "|cffffffffMit diesem Kommando werden Geister-Bots auf dem nächsten Friedhof wiederbelebt.\n" ..
                "Die Ausführreihenfolge zeigt die Empfänger des Befehls.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Group-Revive auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r"
        },
        rogue = {
            tankAssist =
                "Tank-Assist|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Assist-Strategie.\n" ..
                "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank-Assist ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            dps = {
                boost =
                    "Boost|cffffffff\n" ..
                    "Aktiviert den Einsatz offensiver Abklingzeiten gemäß der Rotation.\n" ..
                    "Funktioniert mit DPS/DPS-AOE/DPS-Assist und Tank-Assist; nicht exklusiv.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Aktivieren/Deaktivieren von Boost|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                dpsAoe =
                    "DPS-AOE|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-AOE-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-AOE ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                dpsAssist =
                    "DPS-Assist|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-Assist-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Assist ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                master = "DPS-Control|cffffffff\nMit dieser Steuereinheit legt man die generelle DPS-Strategie fest.|r",
                stealth =
                    "Verstohlenheit|cffffffff\n" ..
                    "Hält den Schurken möglichst oft verstohlen und bevorzugt verstohlene Eröffnungen.\n" ..
                    "Kompatibel mit DPS-Modi. Für das Verhalten im Kampf\n" ..
                    "verwende |cffffd200Verstohlen (Kampf)|cffffffff.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Aktivieren/Deaktivieren der Verstohlenheit|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                stealthed =
                    "Verstohlen (Kampf)|cffffffff\n" ..
                    "Bevorzugt Kämpfen in Verstohlenheit; nähert sich verstohlen.\n" ..
                    "Nutzen verstohlener Eröffnungen; kann DPS pausieren, um erneut zu verstohlenen.\n" ..
                    "„Verstohlen (Kampf)“ und DPS/DPS-AOE/DPS-Assist schließen sich aus.\n" ..
                    "Es kann nur eine Strategie aktiv sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Aktivieren/Deaktivieren|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r"
            },
            locks = {
                bags = "Kisten in seinen Taschen",
                master = "Schlösser\n|cffffffffWas dieser Schurke öffnet.|r",
                near = "Die nächste verschlossene Tür oder Truhe",
                trade = "Die Kiste im Handelsfenster"
            }
        },
        rtsc = {
            all =
                "All-Selector\n" ..
                "|cffffffffMit dieser Schaltfläche werden alle Bots ausgewählt und an einen Standort entsendet.\n" ..
                "Linksklicken und anschließend mit dem AEDM-Zauber einen Standort markieren.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um alle Bots zu entsenden|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklicken um alle Bots auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            cancel = "Niemand ist mehr ausgewählt",
            dps =
                "DPS-Selector\n" ..
                "|cffffffffMit dieser Schaltfläche werden die DPS-Bots ausgewählt und an einen Standort entsendet.\n" ..
                "Linksklicken und anschließend mit dem AEDM-Zauber einen Standort markieren.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die DPS-Bots zu entsenden|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklicken um die DPS-Bots auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            group1 =
                "Group-Selector\n" ..
                "|cffffffffMit dieser Schaltfläche wird die 1te Gruppe ausgewählt und an einen Standort entsendet.\n" ..
                "Linksklicken und anschließend mit dem AEDM-Zauber einen Standort markieren.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die 1te Gruppe zu entsenden|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklicken um die 1te Gruppe auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            group2 =
                "Group-Selector\n" ..
                "|cffffffffMit dieser Schaltfläche wird die 2te Gruppe ausgewählt und an einen Standort entsendet.\n" ..
                "Linksklicken und anschließend mit dem AEDM-Zauber einen Standort markieren.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die 2te Gruppe zu entsenden|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklicken um die 2te Gruppe auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            group3 =
                "Group-Selector\n" ..
                "|cffffffffMit dieser Schaltfläche wird die 3te Gruppe ausgewählt und an einen Standort entsendet.\n" ..
                "Linksklicken und anschließend mit dem AEDM-Zauber einen Standort markieren.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die 3te Gruppe zu entsenden|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklicken um die 3te Gruppe auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            group4 =
                "Group-Selector\n" ..
                "|cffffffffMit dieser Schaltfläche wird die 4te Gruppe ausgewählt und an einen Standort entsendet.\n" ..
                "Linksklicken und anschließend mit dem AEDM-Zauber einen Standort markieren.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die 4te Gruppe zu entsenden|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklicken um die 4te Gruppe auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            group5 =
                "Group-Selector\n" ..
                "|cffffffffMit dieser Schaltfläche wird die 5te Gruppe ausgewählt und an einen Standort entsendet.\n" ..
                "Linksklicken und anschließend mit dem AEDM-Zauber einen Standort markieren.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die 5te Gruppe zu entsenden|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklicken um die 5te Gruppe auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            guard = "Die Bots bewachen den Ort, an den du sie schickst",
            healer =
                "Healer-Selector\n" ..
                "|cffffffffMit dieser Schaltfläche werden die Heiler-Bots ausgewählt und an einen Standort entsendet.\n" ..
                "Linksklicken und anschließend mit dem AEDM-Zauber einen Standort markieren.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Heiler-Bots zu entsenden|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklicken um die Heiler-Bots auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            melee =
                "Melee-Selector\n" ..
                "|cffffffffMit dieser Schaltfläche werden die Nahkämpfer ausgewählt und an einen Standort entsendet.\n" ..
                "Linksklicken und anschließend mit dem AEDM-Zauber einen Standort markieren.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Nahkämpfer zu entsenden|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklicken um die Nahkämpfer auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            place =
                "Ort\n" ..
                "|cffff0000Linksklick, um die leuchtenden Bots oder alle dorthin zu schicken|r\n" ..
                "|cffff0000Rechtsklick, um einen neuen Ort zu merken: zeige mit dem Zauber darauf|r",
            ranged =
                "Ranged-Selector\n" ..
                "|cffffffffMit dieser Schaltfläche werden die Fernkämpfer ausgewählt und an einen Standort entsendet.\n" ..
                "Linksklicken und anschließend mit dem AEDM-Zauber einen Standort markieren.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Fernkämpfer zu entsenden|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklicken um die Fernkämpfer auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r",
            tank =
                "Tank-Selector\n" ..
                "|cffffffffMit dieser Schaltfläche werden die Tank-Bots ausgewählt und an einen Standort entsendet.\n" ..
                "Linksklicken und anschließend mit dem AEDM-Zauber einen Standort markieren.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um die Tank-Bots zu entsenden|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklicken um die Tank-Bots auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r"
        },
        shaman = {
            heal =
                "Heal|cffffffff\n" ..
                "Diese Strategie macht den Shamanen zum Heiler.\n" ..
                "Caster, Melee und Heal schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Heal ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            tankAssist =
                "Tank-Assist|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Assist-Strategie.\n" ..
                "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank-Assist ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            ctotem = {
                airtot = "Lufttotems",
                cleansing =
                    "Reinigung\n\n|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                eabind =
                    "Erdfesselung\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                earthtot = "Erdtotems",
                fireres =
                    "Feuerwiderstand\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                firetot = "Feuertotems",
                fltong =
                    "Flammenzunge\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                frostres =
                    "Frostwiderstand\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                grounding =
                    "Erdung\n\n|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                healstream =
                    "Heilungsstrom\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                magma = "Magma\n\n|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                manasprin =
                    "Manaquelle\n\n|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                natres =
                    "Naturwiderstand\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                place = "Totems stellen\n|cffffffffStellt jetzt seine Totems.|r",
                searing =
                    "Verbrennung\n\n|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                stoe =
                    "Erdstärke\n\n|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                stoskin =
                    "Steinhaut\n\n|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                towrath =
                    "Totem des Zorns\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                tremor =
                    "Erdzittern\n\n|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                watertot = "Wassertotems",
                windfury =
                    "Windzorn\n\n|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n",
                wrhatair =
                    "Zorn der Luft\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um dieses Totem auszuwählen oder die Auswahl aufzuheben|r\n"
            },
            dps = {
                dpsAoe =
                    "DPS-AOE|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-AOE-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-AOE ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                dpsAssist =
                    "DPS-Assist|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-Assist-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Assist ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                healerdps =
                    "Heiler-DPS|cffffffff\n" ..
                    "Aktiviert die Heiler-DPS-Strategie.\n" ..
                    "Der Heiler wird Schaden verursachen und sich gleichzeitig weiterhin auf das Heilen konzentrieren.\n" ..
                    "Heiler-DPS, DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um Heiler-DPS zu aktivieren oder zu deaktivieren|r\n" ..
                    "|cf9999999(Ausführungsreihenfolge: Bot)|r",
                master = "DPS-Control|cffffffff\nMit dieser Steuereinheit legt man die generelle DPS-Strategie fest.|r"
            },
            playbook = {
                caster =
                    "Caster|cffffffff\n" ..
                    "Diese Strategie macht den Shamanen zum Zauberer.\n" ..
                    "Caster, Melee und Heal schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Caster ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                cure =
                    "Heilen|cffffffff\n" ..
                    "Aktiviert die Heilungs-Strategie.\n" ..
                    "Der Bot wird, wenn möglich, Gifte, Flüche und Krankheiten entfernen.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick, um Heilen zu aktivieren oder zu deaktivieren|r\n" ..
                    "|cf9999999(Ausführungsreihenfolge: Bot)|r",
                master = "Playbook|cffffffff\nIm Playbook findet man die Klassen-typischen Strategien.|r",
                melee =
                    "Melee|cffffffff\n" ..
                    "Diese Strategie macht den Shamanen zum Nahkämpfer.\n" ..
                    "Caster, Melee und Heal schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um Melee ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r"
            }
        },
        sliders = {
            automatic = "Automatisch",
            language = "Sprache",
            reload = "Dafür muss das Spiel seine Fenster neu laden. Jetzt?",
            size = "Größe der Leiste (%)",
            burst = "Maximale Burst",
            frametitle = "MultiBot — Optionen",
            invite = "Einladungs-Schleifenintervall",
            layer = "Ebene des Bildschirms",
            rate = "Nachrichten pro Sekunde",
            rstbutn = "Zurücksetzen",
            stats = "Statistik-Ping-Intervall"
        },
        summon = {
            group =
                "Group-Summon\n" ..
                "|cffffffffMit diesem Kommando ruft man die Gruppe an seine Position.\n" ..
                "Die Ausführreihenfolge zeigt die Empfänger des Befehls.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Group-Summon auszuführen|r\n" ..
                "|cff999999(Ausführreihenfolge: Raid, Party)|r"
        },
        unit = {
            button =
                "|cffffffff\n" ..
                "Mit dieser Schaltfläche kann man NAME in seine Gruppe ein- oder ausladen.\n" ..
                "MultiBot wird den Playerbot nach seinen Kampf- und Nicht-Kampf-Strategien fragen.\n" ..
                "Die Strategien können mit der linken und rechten Schaltflächenleiste konfiguriert werden.\n" ..
                "Die Schaltflächenleisten erscheinen nach dem einalden eines Bots.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um NAME einzuladen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r\n" ..
                "\n" ..
                "|cffff0000Rechtsklicken um NAME auszuladen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            selfbot =
                "Selfbot\n" ..
                "|cffffffffDiese Schaltfläche schaltet den Selfbot-Modus ein und aus.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Selfbot ein- oder auszuschalten|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r"
        },
        units = {
            actives =
                "Roster-Filter\n" ..
                "|cffffffffZeigt alle aktiven Gruppen-Mitglieder an.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um den Aktiv-Roster auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            loginall =
                "Alle Bots einloggen\n|cffffffffAlle Charaktere deines Accounts. Das dauert einen Moment.|r",
            logoutall =
                "Alle Bots ausloggen\n|cffffffffAlle deine Bots verlassen das Spiel.|r",
            deathknight =
                "Klassen-Filter\n" ..
                "|cffffffffFiltert die Einheiten nach Todesrittern.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um nach Todesrittern zu filtern|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            druid =
                "Klassen-Filter\n" ..
                "|cffffffffFiltert die Einheiten nach Druiden.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um nach Druiden zu filtern|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            favorites =
                "Roster-Filter\n" ..
                "|cffffffffNur die Bots anzeigen, die du als Favoriten markiert hast.|r\n" ..
                "\n" ..
                "|cffff0000Linksklick zum Aktivieren|r\n" ..
                "|cff999999(Ausgeführt von: System)|r",
            filter =
                "Klassen-Filter\n" ..
                "|cffffffffMit dem Klassen-Filter kann man die Einheiten nach ihrer Klasse filtern.|r",
            friends =
                "Roster-Filter\n" ..
                "|cffffffffZeigt den Freunde-Roster.\n" ..
                "Der Freund-Roster zeigt nicht deine eignen Character und nicht die Gilden-Mitglieder an.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um den Freunde-Roster auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            hunter =
                "Klassen-Filter\n" ..
                "|cffffffffFiltert die Einheiten nach Jägern.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um nach Jägern zu filtern|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            invite =
                "Invite-Control\n" ..
                "|cffffffffMit dieser Steuereinheit kann man die Gruppe automatisch auffüllen.\n" ..
                "Die linke Schaltfläche ist für 'Party-Invite', die rechten Schaltflächen sind für 'Raid-Invite'.|r",
            inviteParty5 =
                "5er Party\n" ..
                "|cffffffffMit dieser Schaltfläche füllt man seine Party auf.\n" ..
                "Diese Funktion nimmt Einheiten vom aktuellen Roster und ignoriert dabei den Klassen-Filter.\n" ..
                "Sie hält am Ende des Rosters oder sobald die Gruppe 5 Mitglieder hat.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Party-Mitglieder einzuladen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            inviteRaid10 =
                "10er Raid\n" ..
                "|cffffffffMit dieser Schaltfläche füllt man sein Raid auf.\n" ..
                "Diese Funktion nimmt Einheiten vom aktuellen Roster und ignoriert dabei den Klassen-Filter.\n" ..
                "Sie hält am Ende des Rosters oder sobald die Gruppe 10 Mitglieder hat.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Raid-Mitglieder einzuladen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            inviteRaid25 =
                "25er Raid\n" ..
                "|cffffffffMit dieser Schaltfläche füllt man sein Raid auf.\n" ..
                "Diese Funktion nimmt Einheiten vom aktuellen Roster und ignoriert dabei den Klassen-Filter.\n" ..
                "Sie hält am Ende des Rosters oder sobald die Gruppe 25 Mitglieder hat.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Raid-Mitglieder einzuladen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            inviteRaid40 =
                "40er Raid\n" ..
                "|cffffffffMit dieser Schaltfläche füllt man sein Raid auf.\n" ..
                "Diese Funktion nimmt Einheiten vom aktuellen Roster und ignoriert dabei den Klassen-Filter.\n" ..
                "Sie hält am Ende des Rosters oder sobald die Gruppe 40 Mitglieder hat.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Raid-Mitglieder einzuladen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            mage =
                "Klassen-Filter\n" ..
                "|cffffffffFiltert die Einheiten nach Magiern.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um nach Magiern zu filtern|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            master =
                "Unit-Control\n" ..
                "|cffffffffIn dieser Steuereinheit findet man die Playerbots.\n" ..
                "Jede Schaltfläche steht für einen Character, Gilden-Mitglied oder Freund.|r",
            members =
                "Roster-Filter\n" ..
                "|cffffffffZeigt den Gilden-Roster.\n" ..
                "Der Gilden-Roster zeigt nicht deine eigenen Character an.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um den Gilden-Roster auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            none =
                "Klassen-Filter\n" ..
                "|cffffffffEntfernt den Klassen-Filter von den Einheiten.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um den Filter zu entfernen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            paladin =
                "Klassen-Filter\n" ..
                "|cffffffffFiltert die Einheiten nach Paladine.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um nach Paladine zu filtern|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            players =
                "Roster-Filter\n" ..
                "|cffffffffZeigt den Playerbot-Roster.\n" ..
                "Normalerweise deine Characteren und Andere welche in der Gruppe verblieben sind.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um den Playerbot-Roster auszuwählen|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            priest =
                "Klassen-Filter\n" ..
                "|cffffffffFiltert die Einheiten nach Priestern.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um nach Priestern zu filtern|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            pvpstatsmaster =
                "PvP-Statistiken\n" ..
                "|cffffffffSende PvP-Statistik-Befehl an...|r\n" ..
                "\n" ..
                "|cffff0000Linksklick, um den anvisierten Bot oder die ganze Gruppe zu fragen|r",
            rogue =
                "Klassen-Filter\n" ..
                "|cffffffffFiltert die Einheiten nach Schurken.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um nach Schurken zu filtern|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            roster =
                "Roster-Filter\n" ..
                "|cffffffffMit dem Roster-Filter kann man zwischen den verschienden Rostern wechseln.|r",
            shaman =
                "Klassen-Filter\n" ..
                "|cffffffffFiltert die Einheiten nach Schamanen.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um nach Schamanen zu filtern|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            warlock =
                "Klassen-Filter\n" ..
                "|cffffffffFiltert die Einheiten nach Hexenmeistern.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um nach Hexenmeistern zu filtern|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r",
            warrior =
                "Klassen-Filter\n" ..
                "|cffffffffFiltert die Einheiten nach Kriegern.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um nach Kriegern zu filtern|r\n" ..
                "|cff999999(Ausführreihenfolge: System)|r"
        },
        warlock = {
            summon = "Ritual der Beschwörung\n|cffffffffBeschwört dein Ziel. Es braucht drei Mitglieder am Ort.|r",
            tank =
                "Tank|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Strategie.\n" ..
                "DPS und Tank schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            tankAssist =
                "Tank-Assist|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Assist-Strategie.\n" ..
                "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank-Assist ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            curses = {
                agony =
                    "Fluch der Pein|cffffffff|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Anwenden dieses Fluchs.|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                doom =
                    "Fluch des Untergangs|cffffffff|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Anwenden dieses Fluchs.|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                elements =
                    "Fluch der Elemente|cffffffff|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Anwenden dieses Fluchs.|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                exhaustion =
                    "Fluch der Erschöpfung|cffffffff|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Anwenden dieses Fluchs.|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                master = "Fluchauswahl|cffffffff\nMit diesem Menü wählst du den anzuwendenden Fluch aus.|r",
                tongues =
                    "Fluch der Sprachen|cffffffff|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Anwenden dieses Fluchs.|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                weakness =
                    "Fluch der Schwäche|cffffffff|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Anwenden dieses Fluchs.|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r"
            },
            dps = {
                dpsAoe =
                    "DPS-AOE|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-AOE-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-AOE ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                dpsAssist =
                    "DPS-Assist|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-Assist-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Assist ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                master = "DPS-Control|cffffffff\nMit dieser Steuereinheit legt man die generelle DPS-Strategie fest.|r",
                metamelee =
                    "Meta Nahkampf|cffffffff\n" ..
                    "Aktiviert die „Meta Nahkampf“-Kampfstrategie des Hexenmeisters.\n" ..
                    "Wenn Metamorphose und Feuerbrand-Aura aktiv sind,\n" ..
                    "wird der Bot in den Nahkampf gehen und sich entsprechend verhalten.\n" ..
                    "Diese Einstellung hat keine Wirkung ohne Metamorphose/Feuerbrand-Aura\n" ..
                    "und ist unabhängig von den DPS/Tank-Assist-Umschaltern.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Aktivieren oder Deaktivieren von Meta Nahkampf|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r"
            },
            pets = {
                felguard =
                    "Teufelswache|cffffffff\n" ..
                    "Beschwört eine Teufelswache.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Beschwören|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                felhunter =
                    "Teufelsjäger|cffffffff\n" ..
                    "Beschwört einen Teufelsjäger.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Beschwören|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                imp =
                    "Wichtel|cffffffff\n" ..
                    "Beschwört einen Wichtel.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Beschwören|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                master = "Begleiterauswahl|cffffffff\nWähle, welchen Dämon der Bot beschwören soll.|r",
                succubus =
                    "Sukkubus|cffffffff\n" ..
                    "Beschwört einen Sukkubus.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Beschwören|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                voidwalker =
                    "Leerwandler|cffffffff\n" ..
                    "Beschwört einen Leerwandler.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Beschwören|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r"
            },
            soulstones = {
                healer =
                    "Heiler|cffffffff\n" ..
                    "Der Bot wird den Seelenstein auf den Heiler anwenden (Nicht-Kampf-Strategie)|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Aktivieren|r\n" ..
                    "|cffff0000Erneut klicken zum Deaktivieren|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                master =
                    "Meister|cffffffff\n" ..
                    "Der Bot wird den Seelenstein auf dich anwenden (Nicht-Kampf-Strategie)|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Aktivieren|r\n" ..
                    "|cffff0000Erneut klicken zum Deaktivieren|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                masterbutton =
                    "NC Seelenstein-Menü|cffffffff\n" ..
                    "Wähle den Bot, auf den der Seelenstein angewendet werden soll.|r",
                self =
                    "Selbst|cffffffff\n" ..
                    "Der Bot wird den Seelenstein auf sich selbst anwenden (Nicht-Kampf-Strategie)|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Aktivieren|r\n" ..
                    "|cffff0000Erneut klicken zum Deaktivieren|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                tank =
                    "Tank|cffffffff\n" ..
                    "Der Bot wird den Seelenstein auf den Tank anwenden (Nicht-Kampf-Strategie)|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Aktivieren|r\n" ..
                    "|cffff0000Erneut klicken zum Deaktivieren|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r"
            },
            stones = {
                firestone =
                    "Feuerstein|cffffffff\n" ..
                    "Feuerstein anwenden (Strategie außerhalb des Kampfes)|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Anwenden|r\n" ..
                    "|cffff0000Erneut Linksklick zum Entfernen|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r",
                master = "Waffenstein-Auswahl|cffffffff\nWähle, welchen Waffenstein der Bot anwenden soll.|r",
                spellstone =
                    "Zauberstein|cffffffff\n" ..
                    "Zauberstein anwenden (Strategie außerhalb des Kampfes)|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklick zum Anwenden|r\n" ..
                    "|cffff0000Erneut Linksklick zum Entfernen|r\n" ..
                    "|cff999999(Ausführungsreihenfolge: Bot)|r"
            }
        },
        warrior = {
            tank =
                "Tank|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Strategie.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            tankAssist =
                "Tank-Assist|cffffffff\n" ..
                "Diese Schaltfläche aktiviert die Tank-Assist-Strategie.\n" ..
                "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                "\n" ..
                "|cffff0000Linksklicken um Tank-Assist ein- oder auszuschalten|r\n" ..
                "|cf9999999(Ausführreihenfolge: Bot)|r",
            dps = {
                dpsAoe =
                    "DPS-AOE|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-AOE-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-AOE ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                dpsAssist =
                    "DPS-Assist|cffffffff\n" ..
                    "Diese Schaltfläche aktiviert die DPS-Assist-Strategie.\n" ..
                    "DPS-AOE, DPS-Assist und Tank-Assist schließen sich gegenseitig aus.\n" ..
                    "Nur eine dieser Strategien kann zeitgleich aktiviert sein.|r\n" ..
                    "\n" ..
                    "|cffff0000Linksklicken um DPS-Assist ein- oder auszuschalten|r\n" ..
                    "|cf9999999(Ausführreihenfolge: Bot)|r",
                master = "DPS-Control|cffffffff\nMit dieser Steuereinheit legt man die generelle DPS-Strategie fest.|r"
            }
        }
    }
}
