scriptTitle = "t240.xex - Button combo"
scriptAuthor = "Tupapa2712"
scriptVersion = 4
scriptDescription = "Choose, detect or create the button combo for t240.xex (Hdd1:\\t240.ini). 16 languages, English by default."
scriptPermissions = { "filesystem" }

local INI_PATH = "Hdd1:\\t240.ini"
local LANG_PATH = "Hdd1:\\t240_combo.ini"
local LEARN_TRIGGER = "Hdd1:\\t240_learn.ini"
local LEARN_RESULT = "Hdd1:\\t240_learn.txt"
local DEFAULT_COMBO = "LT+RT+L3+R3"

-- Combinaciones de serie.
local PRESETS = {
    "LT+RT+L3+R3",
    "START+BACK",
    "LB+RB",
    "LT+RT",
    "A+B+X+Y",
    "A+B",
    "X+Y",
    "LB+RB+LT+RT",
}

-- Botones que entiende t240.xex y sus alias (igual que en el plugin).
local ALIASES = {
    ["A"] = "A",
    ["B"] = "B",
    ["X"] = "X",
    ["Y"] = "Y",
    ["LB"] = "LB",
    ["RB"] = "RB",
    ["LT"] = "LT",
    ["RT"] = "RT",
    ["BACK"] = "BACK",
    ["SELECT"] = "BACK",
    ["START"] = "START",
    ["L3"] = "L3",
    ["R3"] = "R3",
    ["UP"] = "UP",
    ["DU"] = "UP",
    ["DOWN"] = "DOWN",
    ["DD"] = "DOWN",
    ["LEFT"] = "LEFT",
    ["DL"] = "LEFT",
    ["RIGHT"] = "RIGHT",
    ["DR"] = "RIGHT",
}

local LANG_ORDER = {
    "en", "es", "fr", "de", "it", "pt", "nl", "no",
    "sv", "pl", "ru", "tr", "ja", "kr", "zh", "tw",
}

local LANG_NAMES = {
    en = "English",
    es = "Español",
    fr = "Français",
    de = "Deutsch",
    it = "Italiano",
    pt = "Português",
    nl = "Nederlands",
    no = "Norsk",
    sv = "Svenska",
    pl = "Polski",
    ru = "Русский",
    tr = "Türkçe",
    ja = "日本語",
    kr = "한국어",
    zh = "中文 (简体)",
    tw = "中文 (繁體)",
}

local STRINGS = {
    en = {
        title_combo = "t240.xex - Combo: %s",
        default_suffix = " (default)",
        menu_preset = "Choose from list",
        menu_detect = "Detect from controller",
        menu_custom = "Create custom combo",
        menu_language = "Language: %s",
        preset_title = "Choose a preset",
        custom_title = "Custom combo",
        custom_prompt = "Type the buttons separated by spaces or +. Valid: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (also SELECT, DU, DD, DL, DR).",
        valid_buttons = "Valid buttons: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nAlso: SELECT, DU, DD, DL, DR.",
        sep_hint = "Separate with space or +. Example: START BACK, X+Y, A B LB RB",
        invalid_title = "Invalid combo",
        invalid_button = "Invalid button: %s",
        empty_input = "No buttons entered.",
        fix = "Fix",
        cancel = "Cancel",
        confirm_title = "New combo",
        confirm_body = "Current: %s\nNew: %s\n\nPress Save to apply or Change to edit.",
        save = "Save",
        change = "Change",
        saved_title = "Combo saved",
        saved_body = "Saved to Hdd1:\\t240.ini\n\ncombo=%s\n\nApplies in a few seconds (the plugin re-reads the file every 5 s). No reboot needed.",
        ok = "OK",
        error_title = "Error",
        write_error = "Could not write %s",
        lang_title = "Select language",
        detect_title = "Detect combo from controller",
        detect_prompt = "Tap A (briefly), then press and hold the buttons you want for about 1 second.\n\nThey are detected automatically and saved. Nothing is typed.",
        detect_listening = "T240Combo: listening... press and hold your buttons.",
        detect_not_ready_title = "t240.xex did not answer",
        detect_not_ready_body = "Check that 240p Dream > Options > Video shows \"Plugin t240.xex: Active\" and that t240.xex v3.2 is installed, then try again.\n\nYou can also create the combo by typing it.",
        detect_timeout_title = "No combo detected",
        detect_timeout_body = "No buttons were detected. Try again and keep the buttons held for 1 second.\n\nYou can also create the combo by typing it.",
    },
    es = {
        title_combo = "t240.xex - Combinación: %s",
        default_suffix = " (por defecto)",
        menu_preset = "Elegir de la lista",
        menu_detect = "Detectar desde el mando",
        menu_custom = "Crear combinación a medida",
        menu_language = "Idioma: %s",
        preset_title = "Elegir combinación",
        custom_title = "Combinación a medida",
        custom_prompt = "Escribe los botones separados por espacio o +. Válidos: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (también SELECT, DU, DD, DL, DR).",
        valid_buttons = "Botones válidos: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nTambién: SELECT, DU, DD, DL, DR.",
        sep_hint = "Separa con espacio o +. Ejemplo: START BACK, X+Y, A B LB RB",
        invalid_title = "Combinación no válida",
        invalid_button = "Botón no válido: %s",
        empty_input = "No escribiste ningún botón.",
        fix = "Corregir",
        cancel = "Cancelar",
        confirm_title = "Nueva combinación",
        confirm_body = "Actual: %s\nNueva: %s\n\nPulsa Guardar para aplicarla o Cambiar para editarla.",
        save = "Guardar",
        change = "Cambiar",
        saved_title = "Combinación guardada",
        saved_body = "Guardado en Hdd1:\\t240.ini\n\ncombo=%s\n\nSe aplica en unos segundos (el plugin relee el fichero cada 5 s). No hace falta reiniciar.",
        ok = "Aceptar",
        error_title = "Error",
        write_error = "No se pudo escribir %s",
        lang_title = "Elegir idioma",
        detect_title = "Detectar combinación desde el mando",
        detect_prompt = "Pulsa A (brevemente) y luego mantén pulsados los botones que quieras durante 1 segundo.\n\nSe detectan y guardan solos. No hay que escribir nada.",
        detect_listening = "T240Combo: escuchando... mantén pulsados tus botones.",
        detect_not_ready_title = "t240.xex no respondió",
        detect_not_ready_body = "Comprueba que 240p Dream > Opciones > Vídeo muestra \"Plugin t240.xex: Activo\" y que tienes t240.xex v3.2 instalado; luego inténtalo otra vez.\n\nTambién puedes crear la combinación escribiéndola.",
        detect_timeout_title = "No se detectó ninguna combinación",
        detect_timeout_body = "No se detectaron botones. Inténtalo otra vez y mantén los botones pulsados 1 segundo.\n\nTambién puedes crear la combinación escribiéndola.",
    },
    fr = {
        title_combo = "t240.xex - Combinaison : %s",
        default_suffix = " (par défaut)",
        menu_preset = "Choisir dans la liste",
        menu_detect = "Détecter depuis la manette",
        menu_custom = "Créer une combinaison",
        menu_language = "Langue : %s",
        preset_title = "Choisir une combinaison",
        custom_title = "Combinaison personnalisée",
        custom_prompt = "Tapez les boutons séparés par des espaces ou +. Valides : A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (aussi SELECT, DU, DD, DL, DR).",
        valid_buttons = "Boutons valides : A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nAussi : SELECT, DU, DD, DL, DR.",
        sep_hint = "Séparez par espace ou +. Ex. : START BACK, X+Y, A B LB RB",
        invalid_title = "Combinaison invalide",
        invalid_button = "Bouton invalide : %s",
        empty_input = "Aucun bouton saisi.",
        fix = "Corriger",
        cancel = "Annuler",
        confirm_title = "Nouvelle combinaison",
        confirm_body = "Actuelle : %s\nNouvelle : %s\n\nAppuyez sur Enregistrer pour appliquer ou Modifier pour éditer.",
        save = "Enregistrer",
        change = "Modifier",
        saved_title = "Combinaison enregistrée",
        saved_body = "Enregistré dans Hdd1:\\t240.ini\n\ncombo=%s\n\nAppliqué dans quelques secondes (le plugin relit le fichier toutes les 5 s). Pas besoin de redémarrer.",
        ok = "OK",
        error_title = "Erreur",
        write_error = "Impossible d'écrire %s",
        lang_title = "Choisir la langue",
        detect_title = "Détecter la combinaison depuis la manette",
        detect_prompt = "Appuyez brièvement sur A, puis maintenez les boutons souhaités pendant environ 1 seconde.\n\nIls sont détectés et enregistrés automatiquement. Rien à taper.",
        detect_listening = "T240Combo : à l'écoute... maintenez vos boutons.",
        detect_not_ready_title = "t240.xex n'a pas répondu",
        detect_not_ready_body = "Vérifiez que 240p Dream > Options > Vidéo affiche \"Plugin t240.xex: Active\" et que t240.xex v3.2 est installé, puis réessayez.\n\nVous pouvez aussi créer la combinaison en la tapant.",
        detect_timeout_title = "Aucune combinaison détectée",
        detect_timeout_body = "Aucun bouton détecté. Réessayez en maintenant les boutons pendant 1 seconde.\n\nVous pouvez aussi créer la combinaison en la tapant.",
    },
    de = {
        title_combo = "t240.xex - Kombination: %s",
        default_suffix = " (Standard)",
        menu_preset = "Aus Liste wählen",
        menu_detect = "Vom Controller erkennen",
        menu_custom = "Eigene Kombination",
        menu_language = "Sprache: %s",
        preset_title = "Kombination wählen",
        custom_title = "Eigene Kombination",
        custom_prompt = "Tasten durch Leerzeichen oder + trennen. Gültig: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (auch SELECT, DU, DD, DL, DR).",
        valid_buttons = "Gültige Tasten: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nAuch: SELECT, DU, DD, DL, DR.",
        sep_hint = "Mit Leerzeichen oder + trennen. Beispiel: START BACK, X+Y, A B LB RB",
        invalid_title = "Ungültige Kombination",
        invalid_button = "Ungültige Taste: %s",
        empty_input = "Keine Taste eingegeben.",
        fix = "Korrigieren",
        cancel = "Abbrechen",
        confirm_title = "Neue Kombination",
        confirm_body = "Aktuell: %s\nNeu: %s\n\nSpeichern zum Anwenden oder Ändern zum Bearbeiten.",
        save = "Speichern",
        change = "Ändern",
        saved_title = "Kombination gespeichert",
        saved_body = "Gespeichert in Hdd1:\\t240.ini\n\ncombo=%s\n\nGilt in wenigen Sekunden (das Plugin liest die Datei alle 5 s neu). Kein Neustart nötig.",
        ok = "OK",
        error_title = "Fehler",
        write_error = "%s konnte nicht geschrieben werden",
        lang_title = "Sprache wählen",
        detect_title = "Kombination vom Controller erkennen",
        detect_prompt = "Drücke kurz A und halte dann die gewünschten Tasten etwa 1 Sekunde lang gedrückt.\n\nSie werden automatisch erkannt und gespeichert. Nichts wird getippt.",
        detect_listening = "T240Combo: hört zu... halte deine Tasten gedrückt.",
        detect_not_ready_title = "t240.xex hat nicht geantwortet",
        detect_not_ready_body = "Prüfe, ob 240p Dream > Optionen > Video \"Plugin t240.xex: Aktiv\" zeigt und t240.xex v3.2 installiert ist, und versuche es erneut.\n\nDu kannst die Kombination auch durch Tippen erstellen.",
        detect_timeout_title = "Keine Kombination erkannt",
        detect_timeout_body = "Keine Tasten erkannt. Versuche es erneut und halte die Tasten 1 Sekunde lang gedrückt.\n\nDu kannst die Kombination auch durch Tippen erstellen.",
    },
    it = {
        title_combo = "t240.xex - Combinazione: %s",
        default_suffix = " (predefinita)",
        menu_preset = "Scegli dalla lista",
        menu_detect = "Rileva dal controller",
        menu_custom = "Crea combinazione",
        menu_language = "Lingua: %s",
        preset_title = "Scegli una combinazione",
        custom_title = "Combinazione personalizzata",
        custom_prompt = "Scrivi i tasti separati da spazi o +. Validi: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (anche SELECT, DU, DD, DL, DR).",
        valid_buttons = "Tasti validi: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nAnche: SELECT, DU, DD, DL, DR.",
        sep_hint = "Separa con spazio o +. Esempio: START BACK, X+Y, A B LB RB",
        invalid_title = "Combinazione non valida",
        invalid_button = "Tasto non valido: %s",
        empty_input = "Nessun tasto inserito.",
        fix = "Correggi",
        cancel = "Annulla",
        confirm_title = "Nuova combinazione",
        confirm_body = "Attuale: %s\nNuova: %s\n\nPremi Salva per applicare o Cambia per modificare.",
        save = "Salva",
        change = "Cambia",
        saved_title = "Combinazione salvata",
        saved_body = "Salvato in Hdd1:\\t240.ini\n\ncombo=%s\n\nSi applica in pochi secondi (il plugin rilegge il file ogni 5 s). Nessun riavvio necessario.",
        ok = "OK",
        error_title = "Errore",
        write_error = "Impossibile scrivere %s",
        lang_title = "Scegli lingua",
        detect_title = "Rileva combinazione dal controller",
        detect_prompt = "Premi A (brevemente), poi tieni premuti i tasti che vuoi per circa 1 secondo.\n\nVengono rilevati e salvati da soli. Non serve scrivere nulla.",
        detect_listening = "T240Combo: in ascolto... tieni premuti i tasti.",
        detect_not_ready_title = "t240.xex non ha risposto",
        detect_not_ready_body = "Controlla che 240p Dream > Opzioni > Video mostri \"Plugin t240.xex: Attivo\" e che t240.xex v3.2 sia installato, poi riprova.\n\nPuoi anche creare la combinazione scrivendola.",
        detect_timeout_title = "Nessuna combinazione rilevata",
        detect_timeout_body = "Nessun tasto rilevato. Riprova tenendo premuti i tasti per 1 secondo.\n\nPuoi anche creare la combinazione scrivendola.",
    },
    pt = {
        title_combo = "t240.xex - Combinação: %s",
        default_suffix = " (padrão)",
        menu_preset = "Escolher da lista",
        menu_detect = "Detectar do controle",
        menu_custom = "Criar combinação",
        menu_language = "Idioma: %s",
        preset_title = "Escolher uma combinação",
        custom_title = "Combinação personalizada",
        custom_prompt = "Digite os botões separados por espaço ou +. Válidos: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (também SELECT, DU, DD, DL, DR).",
        valid_buttons = "Botões válidos: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nTambém: SELECT, DU, DD, DL, DR.",
        sep_hint = "Separe com espaço ou +. Exemplo: START BACK, X+Y, A B LB RB",
        invalid_title = "Combinação inválida",
        invalid_button = "Botão inválido: %s",
        empty_input = "Nenhum botão digitado.",
        fix = "Corrigir",
        cancel = "Cancelar",
        confirm_title = "Nova combinação",
        confirm_body = "Atual: %s\nNova: %s\n\nPressione Salvar para aplicar ou Alterar para editar.",
        save = "Salvar",
        change = "Alterar",
        saved_title = "Combinação salva",
        saved_body = "Salvo em Hdd1:\\t240.ini\n\ncombo=%s\n\nAplica em alguns segundos (o plugin relê o arquivo a cada 5 s). Não precisa reiniciar.",
        ok = "OK",
        error_title = "Erro",
        write_error = "Não foi possível escrever %s",
        lang_title = "Escolher idioma",
        detect_title = "Detectar combinação do controle",
        detect_prompt = "Pressione A (rapidamente) e depois segure os botões que quiser por cerca de 1 segundo.\n\nEles são detectados e salvos automaticamente. Não precisa digitar nada.",
        detect_listening = "T240Combo: ouvindo... mantenha os botões pressionados.",
        detect_not_ready_title = "t240.xex não respondeu",
        detect_not_ready_body = "Verifique se 240p Dream > Opções > Vídeo mostra \"Plugin t240.xex: Ativo\" e se t240.xex v3.2 está instalado, depois tente de novo.\n\nVocê também pode criar a combinação digitando.",
        detect_timeout_title = "Nenhuma combinação detectada",
        detect_timeout_body = "Nenhum botão detectado. Tente de novo e mantenha os botões pressionados por 1 segundo.\n\nVocê também pode criar a combinação digitando.",
    },
    nl = {
        title_combo = "t240.xex - Combinatie: %s",
        default_suffix = " (standaard)",
        menu_preset = "Kies uit lijst",
        menu_detect = "Van controller detecteren",
        menu_custom = "Eigen combinatie",
        menu_language = "Taal: %s",
        preset_title = "Kies een combinatie",
        custom_title = "Eigen combinatie",
        custom_prompt = "Typ de knoppen gescheiden door spaties of +. Geldig: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (ook SELECT, DU, DD, DL, DR).",
        valid_buttons = "Geldige knoppen: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nOok: SELECT, DU, DD, DL, DR.",
        sep_hint = "Scheid met spatie of +. Voorbeeld: START BACK, X+Y, A B LB RB",
        invalid_title = "Ongeldige combinatie",
        invalid_button = "Ongeldige knop: %s",
        empty_input = "Geen knoppen ingevoerd.",
        fix = "Herstellen",
        cancel = "Annuleren",
        confirm_title = "Nieuwe combinatie",
        confirm_body = "Huidig: %s\nNieuw: %s\n\nDruk op Opslaan om toe te passen of Wijzigen om aan te passen.",
        save = "Opslaan",
        change = "Wijzigen",
        saved_title = "Combinatie opgeslagen",
        saved_body = "Opgeslagen in Hdd1:\\t240.ini\n\ncombo=%s\n\nActief binnen enkele seconden (de plugin leest het bestand elke 5 s opnieuw). Geen herstart nodig.",
        ok = "OK",
        error_title = "Fout",
        write_error = "Kan %s niet schrijven",
        lang_title = "Kies taal",
        detect_title = "Combinatie van controller detecteren",
        detect_prompt = "Druk kort op A en houd daarna de gewenste knoppen ongeveer 1 seconde ingedrukt.\n\nZe worden automatisch gedetecteerd en opgeslagen. Je hoeft niets te typen.",
        detect_listening = "T240Combo: luistert... houd je knoppen ingedrukt.",
        detect_not_ready_title = "t240.xex reageerde niet",
        detect_not_ready_body = "Controleer of 240p Dream > Opties > Video \"Plugin t240.xex: Actief\" toont en of t240.xex v3.2 is geïnstalleerd, en probeer het opnieuw.\n\nJe kunt de combinatie ook typen.",
        detect_timeout_title = "Geen combinatie gedetecteerd",
        detect_timeout_body = "Geen knoppen gedetecteerd. Probeer het opnieuw en houd de knoppen 1 seconde ingedrukt.\n\nJe kunt de combinatie ook typen.",
    },
    no = {
        title_combo = "t240.xex - Kombinasjon: %s",
        default_suffix = " (standard)",
        menu_preset = "Velg fra listen",
        menu_detect = "Oppdag fra kontrolleren",
        menu_custom = "Lag egen kombinasjon",
        menu_language = "Språk: %s",
        preset_title = "Velg en kombinasjon",
        custom_title = "Egen kombinasjon",
        custom_prompt = "Skriv knappene atskilt med mellomrom eller +. Gyldige: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (også SELECT, DU, DD, DL, DR).",
        valid_buttons = "Gyldige knapper: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nOgså: SELECT, DU, DD, DL, DR.",
        sep_hint = "Skill med mellomrom eller +. Eksempel: START BACK, X+Y, A B LB RB",
        invalid_title = "Ugyldig kombinasjon",
        invalid_button = "Ugyldig knapp: %s",
        empty_input = "Ingen knapper skrevet inn.",
        fix = "Rett",
        cancel = "Avbryt",
        confirm_title = "Ny kombinasjon",
        confirm_body = "Nåværende: %s\nNy: %s\n\nTrykk Lagre for å bruke eller Endre for å redigere.",
        save = "Lagre",
        change = "Endre",
        saved_title = "Kombinasjon lagret",
        saved_body = "Lagret i Hdd1:\\t240.ini\n\ncombo=%s\n\nBrukes om noen sekunder (plugin leser filen på nytt hvert 5. sekund). Ingen omstart nødvendig.",
        ok = "OK",
        error_title = "Feil",
        write_error = "Kunne ikke skrive %s",
        lang_title = "Velg språk",
        detect_title = "Oppdag kombinasjon fra kontrolleren",
        detect_prompt = "Trykk kort på A, og hold deretter knappene du vil ha i omtrent 1 sekund.\n\nDe oppdages og lagres automatisk. Ingenting må skrives.",
        detect_listening = "T240Combo: lytter... hold knappene inne.",
        detect_not_ready_title = "t240.xex svarte ikke",
        detect_not_ready_body = "Sjekk at 240p Dream > Alternativer > Video viser \"Plugin t240.xex: Aktiv\" og at t240.xex v3.2 er installert, og prøv igjen.\n\nDu kan også lage kombinasjonen ved å skrive den.",
        detect_timeout_title = "Ingen kombinasjon oppdaget",
        detect_timeout_body = "Ingen knapper ble oppdaget. Prøv igjen og hold knappene inne i 1 sekund.\n\nDu kan også lage kombinasjonen ved å skrive den.",
    },
    sv = {
        title_combo = "t240.xex - Kombination: %s",
        default_suffix = " (standard)",
        menu_preset = "Välj från listan",
        menu_detect = "Identifiera från handkontrollen",
        menu_custom = "Skapa egen kombination",
        menu_language = "Språk: %s",
        preset_title = "Välj en kombination",
        custom_title = "Egen kombination",
        custom_prompt = "Skriv knapparna åtskilda med mellanslag eller +. Giltiga: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (även SELECT, DU, DD, DL, DR).",
        valid_buttons = "Giltiga knappar: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nÄven: SELECT, DU, DD, DL, DR.",
        sep_hint = "Separera med mellanslag eller +. Exempel: START BACK, X+Y, A B LB RB",
        invalid_title = "Ogiltig kombination",
        invalid_button = "Ogiltig knapp: %s",
        empty_input = "Inga knappar angivna.",
        fix = "Rätta",
        cancel = "Avbryt",
        confirm_title = "Ny kombination",
        confirm_body = "Nuvarande: %s\nNy: %s\n\nTryck Spara för att använda eller Ändra för att redigera.",
        save = "Spara",
        change = "Ändra",
        saved_title = "Kombination sparad",
        saved_body = "Sparad i Hdd1:\\t240.ini\n\ncombo=%s\n\nAnvänds inom några sekunder (plugin läser filen igen var 5:e sekund). Ingen omstart behövs.",
        ok = "OK",
        error_title = "Fel",
        write_error = "Kunde inte skriva %s",
        lang_title = "Välj språk",
        detect_title = "Identifiera kombination från handkontrollen",
        detect_prompt = "Tryck kort på A och håll sedan knapparna du vill ha i ungefär 1 sekund.\n\nDe identifieras och sparas automatiskt. Inget behöver skrivas.",
        detect_listening = "T240Combo: lyssnar... håll knapparna intryckta.",
        detect_not_ready_title = "t240.xex svarade inte",
        detect_not_ready_body = "Kontrollera att 240p Dream > Alternativ > Video visar \"Plugin t240.xex: Aktiv\" och att t240.xex v3.2 är installerat, försök sedan igen.\n\nDu kan också skapa kombinationen genom att skriva den.",
        detect_timeout_title = "Ingen kombination identifierad",
        detect_timeout_body = "Inga knappar identifierades. Försök igen och håll knapparna intryckta i 1 sekund.\n\nDu kan också skapa kombinationen genom att skriva den.",
    },
    pl = {
        title_combo = "t240.xex - Kombinacja: %s",
        default_suffix = " (domyślna)",
        menu_preset = "Wybierz z listy",
        menu_detect = "Wykryj z pada",
        menu_custom = "Utwórz własną",
        menu_language = "Język: %s",
        preset_title = "Wybierz kombinację",
        custom_title = "Własna kombinacja",
        custom_prompt = "Wpisz przyciski oddzielone spacją lub +. Prawidłowe: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (też SELECT, DU, DD, DL, DR).",
        valid_buttons = "Prawidłowe przyciski: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nTeż: SELECT, DU, DD, DL, DR.",
        sep_hint = "Oddziel spacją lub +. Przykład: START BACK, X+Y, A B LB RB",
        invalid_title = "Nieprawidłowa kombinacja",
        invalid_button = "Nieprawidłowy przycisk: %s",
        empty_input = "Nie wpisano żadnego przycisku.",
        fix = "Popraw",
        cancel = "Anuluj",
        confirm_title = "Nowa kombinacja",
        confirm_body = "Obecna: %s\nNowa: %s\n\nNaciśnij Zapisz, aby użyć, lub Zmień, aby edytować.",
        save = "Zapisz",
        change = "Zmień",
        saved_title = "Kombinacja zapisana",
        saved_body = "Zapisano w Hdd1:\\t240.ini\n\ncombo=%s\n\nDziała po kilku sekundach (wtyczka co 5 s czyta plik od nowa). Bez restartu.",
        ok = "OK",
        error_title = "Błąd",
        write_error = "Nie można zapisać %s",
        lang_title = "Wybierz język",
        detect_title = "Wykryj kombinację z pada",
        detect_prompt = "Naciśnij krótko A, a potem przytrzymaj wybrane przyciski przez około 1 sekundę.\n\nZostaną wykryte i zapisane automatycznie. Niczego nie trzeba wpisywać.",
        detect_listening = "T240Combo: nasłuchuje... przytrzymaj przyciski.",
        detect_not_ready_title = "t240.xex nie odpowiedział",
        detect_not_ready_body = "Sprawdź, czy 240p Dream > Opcje > Wideo pokazuje \"Plugin t240.xex: Aktywny\" i czy zainstalowano t240.xex v3.2, potem spróbuj ponownie.\n\nMożesz też utworzyć kombinację, wpisując ją.",
        detect_timeout_title = "Nie wykryto kombinacji",
        detect_timeout_body = "Nie wykryto przycisków. Spróbuj ponownie i przytrzymaj przyciski przez 1 sekundę.\n\nMożesz też utworzyć kombinację, wpisując ją.",
    },
    ru = {
        title_combo = "t240.xex - Комбинация: %s",
        default_suffix = " (по умолчанию)",
        menu_preset = "Выбрать из списка",
        menu_detect = "Определить с геймпада",
        menu_custom = "Создать свою",
        menu_language = "Язык: %s",
        preset_title = "Выберите комбинацию",
        custom_title = "Своя комбинация",
        custom_prompt = "Введите кнопки через пробел или +. Допустимы: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (также SELECT, DU, DD, DL, DR).",
        valid_buttons = "Допустимые кнопки: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nТакже: SELECT, DU, DD, DL, DR.",
        sep_hint = "Разделяйте пробелом или +. Пример: START BACK, X+Y, A B LB RB",
        invalid_title = "Неверная комбинация",
        invalid_button = "Неверная кнопка: %s",
        empty_input = "Кнопки не введены.",
        fix = "Исправить",
        cancel = "Отмена",
        confirm_title = "Новая комбинация",
        confirm_body = "Сейчас: %s\nНовая: %s\n\nНажмите Сохранить для применения или Изменить для правки.",
        save = "Сохранить",
        change = "Изменить",
        saved_title = "Комбинация сохранена",
        saved_body = "Сохранено в Hdd1:\\t240.ini\n\ncombo=%s\n\nПрименится через несколько секунд (плагин перечитывает файл каждые 5 с). Перезагрузка не нужна.",
        ok = "ОК",
        error_title = "Ошибка",
        write_error = "Не удалось записать %s",
        lang_title = "Выберите язык",
        detect_title = "Определить комбинацию с геймпада",
        detect_prompt = "Коротко нажмите A, затем удерживайте нужные кнопки около 1 секунды.\n\nОни определяются и сохраняются автоматически. Вводить ничего не нужно.",
        detect_listening = "T240Combo: слушает... удерживайте кнопки.",
        detect_not_ready_title = "t240.xex не ответил",
        detect_not_ready_body = "Проверьте, что 240p Dream > Опции > Видео показывает \"Plugin t240.xex: Active\" и установлен t240.xex v3.2, затем повторите.\n\nКомбинацию также можно создать вручную.",
        detect_timeout_title = "Комбинация не определена",
        detect_timeout_body = "Кнопки не определены. Повторите попытку и удерживайте кнопки 1 секунду.\n\nКомбинацию также можно создать вручную.",
    },
    tr = {
        title_combo = "t240.xex - Kombinasyon: %s",
        default_suffix = " (varsayılan)",
        menu_preset = "Listeden seç",
        menu_detect = "Koldan algıla",
        menu_custom = "Özel kombinasyon",
        menu_language = "Dil: %s",
        preset_title = "Kombinasyon seç",
        custom_title = "Özel kombinasyon",
        custom_prompt = "Tuşları boşluk veya + ile ayırın. Geçerli: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (ayrıca SELECT, DU, DD, DL, DR).",
        valid_buttons = "Geçerli tuşlar: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nAyrıca: SELECT, DU, DD, DL, DR.",
        sep_hint = "Boşluk veya + ile ayırın. Örnek: START BACK, X+Y, A B LB RB",
        invalid_title = "Geçersiz kombinasyon",
        invalid_button = "Geçersiz tuş: %s",
        empty_input = "Tuş girilmedi.",
        fix = "Düzelt",
        cancel = "İptal",
        confirm_title = "Yeni kombinasyon",
        confirm_body = "Şu anki: %s\nYeni: %s\n\nUygulamak için Kaydet, düzenlemek için Değiştir'e basın.",
        save = "Kaydet",
        change = "Değiştir",
        saved_title = "Kombinasyon kaydedildi",
        saved_body = "Hdd1:\\t240.ini konumuna kaydedildi\n\ncombo=%s\n\nBirkaç saniye içinde uygulanır (eklenti dosyayı 5 saniyede bir okur). Yeniden başlatma gerekmez.",
        ok = "Tamam",
        error_title = "Hata",
        write_error = "%s yazılamadı",
        lang_title = "Dil seç",
        detect_title = "Kombinasyonu koldan algıla",
        detect_prompt = "Kısaca A'ya basın, ardından istediğiniz tuşları yaklaşık 1 saniye basılı tutun.\n\nOtomatik algılanır ve kaydedilir. Bir şey yazmanız gerekmez.",
        detect_listening = "T240Combo: dinliyor... tuşları basılı tutun.",
        detect_not_ready_title = "t240.xex yanıt vermedi",
        detect_not_ready_body = "240p Dream > Seçenekler > Video bölümünün \"Plugin t240.xex: Etkin\" gösterdiğini ve t240.xex v3.2'ün kurulu olduğunu kontrol edip tekrar deneyin.\n\nKombinasyonu yazarak da oluşturabilirsiniz.",
        detect_timeout_title = "Kombinasyon algılanmadı",
        detect_timeout_body = "Tuş algılanmadı. Tekrar deneyin ve tuşları 1 saniye basılı tutun.\n\nKombinasyonu yazarak da oluşturabilirsiniz.",
    },
    ja = {
        title_combo = "t240.xex - コンボ: %s",
        default_suffix = " (デフォルト)",
        menu_preset = "リストから選ぶ",
        menu_detect = "コントローラーから検出",
        menu_custom = "カスタム作成",
        menu_language = "言語: %s",
        preset_title = "コンボを選ぶ",
        custom_title = "カスタムコンボ",
        custom_prompt = "ボタンをスペースか + で区切って入力。有効: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (SELECT, DU, DD, DL, DR も可)。",
        valid_buttons = "有効なボタン: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\nその他: SELECT, DU, DD, DL, DR",
        sep_hint = "スペースか + で区切ります。例: START BACK, X+Y, A B LB RB",
        invalid_title = "無効なコンボ",
        invalid_button = "無効なボタン: %s",
        empty_input = "ボタンが入力されていません。",
        fix = "修正",
        cancel = "キャンセル",
        confirm_title = "新しいコンボ",
        confirm_body = "現在: %s\n新規: %s\n\n保存で適用、変更で編集します。",
        save = "保存",
        change = "変更",
        saved_title = "コンボを保存しました",
        saved_body = "Hdd1:\\t240.ini に保存しました\n\ncombo=%s\n\n数秒で反映されます (プラグインは5秒ごとに読み直します)。再起動不要。",
        ok = "OK",
        error_title = "エラー",
        write_error = "%s に書き込めませんでした",
        lang_title = "言語を選ぶ",
        detect_title = "コントローラーからコンボを検出",
        detect_prompt = "A を短く押してから、使いたいボタンを約 1 秒間押し続けてください。\n\n自動で検出して保存します。入力は不要です。",
        detect_listening = "T240Combo: 待機中...ボタンを押し続けてください。",
        detect_not_ready_title = "t240.xex が応答しません",
        detect_not_ready_body = "240p Dream > オプション > ビデオに \"Plugin t240.xex: Active\" と表示され、t240.xex v3.2 が入っているか確認して再度お試しください。\n\nコンボを手入力で作成することもできます。",
        detect_timeout_title = "コンボを検出できませんでした",
        detect_timeout_body = "ボタンが検出されませんでした。もう一度、ボタンを 1 秒間押し続けてください。\n\nコンボを手入力で作成することもできます。",
    },
    kr = {
        title_combo = "t240.xex - 조합: %s",
        default_suffix = " (기본값)",
        menu_preset = "목록에서 선택",
        menu_detect = "컨트롤러에서 감지",
        menu_custom = "사용자 조합 만들기",
        menu_language = "언어: %s",
        preset_title = "조합 선택",
        custom_title = "사용자 조합",
        custom_prompt = "버튼을 공백이나 +로 구분해 입력하세요. 유효: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (SELECT, DU, DD, DL, DR도 가능).",
        valid_buttons = "유효한 버튼: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\n추가: SELECT, DU, DD, DL, DR",
        sep_hint = "공백이나 +로 구분하세요. 예: START BACK, X+Y, A B LB RB",
        invalid_title = "잘못된 조합",
        invalid_button = "잘못된 버튼: %s",
        empty_input = "입력한 버튼이 없습니다.",
        fix = "수정",
        cancel = "취소",
        confirm_title = "새 조합",
        confirm_body = "현재: %s\n새 조합: %s\n\n저장을 누르면 적용, 변경을 누르면 편집합니다.",
        save = "저장",
        change = "변경",
        saved_title = "조합 저장됨",
        saved_body = "Hdd1:\\t240.ini에 저장됨\n\ncombo=%s\n\n몇 초 후 적용됩니다 (플러그인이 5초마다 파일을 다시 읽음). 재부팅 불필요.",
        ok = "확인",
        error_title = "오류",
        write_error = "%s에 쓸 수 없습니다",
        lang_title = "언어 선택",
        detect_title = "컨트롤러에서 조합 감지",
        detect_prompt = "A를 짧게 누른 다음 원하는 버튼을 약 1초 동안 누르고 계세요.\n\n자동으로 감지되어 저장됩니다. 입력할 필요가 없습니다.",
        detect_listening = "T240Combo: 듣는 중... 버튼을 누르고 계세요.",
        detect_not_ready_title = "t240.xex가 응답하지 않습니다",
        detect_not_ready_body = "240p Dream > 옵션 > 비디오에 \"Plugin t240.xex: Active\"가 표시되고 t240.xex v3.2이 설치되어 있는지 확인한 뒤 다시 시도하세요.\n\n조합을 직접 입력해 만들 수도 있습니다.",
        detect_timeout_title = "조합을 감지하지 못했습니다",
        detect_timeout_body = "버튼이 감지되지 않았습니다. 다시 시도하고 버튼을 1초 동안 누르고 계세요.\n\n조합을 직접 입력해 만들 수도 있습니다.",
    },
    zh = {
        title_combo = "t240.xex - 组合键: %s",
        default_suffix = " (默认)",
        menu_preset = "从列表选择",
        menu_detect = "从手柄检测",
        menu_custom = "自定义组合键",
        menu_language = "语言: %s",
        preset_title = "选择组合键",
        custom_title = "自定义组合键",
        custom_prompt = "用空格或 + 分隔按钮。有效: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (也可用 SELECT, DU, DD, DL, DR)。",
        valid_buttons = "有效按钮: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\n也可用: SELECT, DU, DD, DL, DR",
        sep_hint = "用空格或 + 分隔。例: START BACK, X+Y, A B LB RB",
        invalid_title = "组合键无效",
        invalid_button = "无效的按钮: %s",
        empty_input = "没有输入按钮。",
        fix = "修正",
        cancel = "取消",
        confirm_title = "新组合键",
        confirm_body = "当前: %s\n新的: %s\n\n按保存应用，按更改编辑。",
        save = "保存",
        change = "更改",
        saved_title = "组合键已保存",
        saved_body = "已保存到 Hdd1:\\t240.ini\n\ncombo=%s\n\n几秒后生效（插件每 5 秒重新读取文件）。无需重启。",
        ok = "确定",
        error_title = "错误",
        write_error = "无法写入 %s",
        lang_title = "选择语言",
        detect_title = "从手柄检测组合键",
        detect_prompt = "短按 A，然后按住你想要的按钮约 1 秒。\n\n会自动检测并保存，无需输入任何内容。",
        detect_listening = "T240Combo：正在监听...请按住按钮。",
        detect_not_ready_title = "t240.xex 没有响应",
        detect_not_ready_body = "请检查 240p Dream > 选项 > 视频 是否显示 \"Plugin t240.xex: Active\"，以及是否已安装 t240.xex v3.2，然后重试。\n\n也可以手动输入创建组合键。",
        detect_timeout_title = "未检测到组合键",
        detect_timeout_body = "未检测到按钮。请重试并按住按钮 1 秒。\n\n也可以手动输入创建组合键。",
    },
    tw = {
        title_combo = "t240.xex - 組合鍵: %s",
        default_suffix = " (預設)",
        menu_preset = "從清單選擇",
        menu_detect = "從手把偵測",
        menu_custom = "自訂組合鍵",
        menu_language = "語言: %s",
        preset_title = "選擇組合鍵",
        custom_title = "自訂組合鍵",
        custom_prompt = "用空格或 + 分隔按鈕。有效: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT (也可用 SELECT, DU, DD, DL, DR)。",
        valid_buttons = "有效按鈕: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT\n也可用: SELECT, DU, DD, DL, DR",
        sep_hint = "用空格或 + 分隔。例: START BACK, X+Y, A B LB RB",
        invalid_title = "組合鍵無效",
        invalid_button = "無效的按鈕: %s",
        empty_input = "沒有輸入按鈕。",
        fix = "修正",
        cancel = "取消",
        confirm_title = "新組合鍵",
        confirm_body = "目前: %s\n新的: %s\n\n按儲存套用，按變更編輯。",
        save = "儲存",
        change = "變更",
        saved_title = "組合鍵已儲存",
        saved_body = "已儲存到 Hdd1:\\t240.ini\n\ncombo=%s\n\n幾秒後生效（外掛每 5 秒重新讀取檔案）。無需重新啟動。",
        ok = "確定",
        error_title = "錯誤",
        write_error = "無法寫入 %s",
        lang_title = "選擇語言",
        detect_title = "從手把偵測組合鍵",
        detect_prompt = "短按 A，然後按住你想要的按鈕約 1 秒。\n\n會自動偵測並儲存，無需輸入任何內容。",
        detect_listening = "T240Combo：正在監聽...請按住按鈕。",
        detect_not_ready_title = "t240.xex 沒有回應",
        detect_not_ready_body = "請檢查 240p Dream > 選項 > 視訊 是否顯示 \"Plugin t240.xex: Active\"，以及是否已安裝 t240.xex v3.2，然後重試。\n\n也可以手動輸入建立組合鍵。",
        detect_timeout_title = "未偵測到組合鍵",
        detect_timeout_body = "未偵測到按鈕。請重試並按住按鈕 1 秒。\n\n也可以手動輸入建立組合鍵。",
    },
}

local function trim(s)
    return (s or ""):match("^%s*(.-)%s*$")
end

-- Acepta los botones separados por +, coma o espacios, en mayusculas o
-- minusculas, quita repetidos y devuelve la combinacion canonica.
local function normalizeCombo(raw)
    local s = string.upper(raw or "")
    s = string.gsub(s, "[,%s]+", "+")
    local out = {}
    local seen = {}
    for part in string.gmatch(s, "[^+]+") do
        local tok = trim(part)
        if tok ~= "" then
            local canon = ALIASES[tok]
            if not canon then
                return nil, "bad", tok
            end
            if not seen[canon] then
                seen[canon] = true
                out[#out + 1] = canon
            end
        end
    end
    if #out == 0 then
        return nil, "empty"
    end
    return table.concat(out, "+")
end

local function readCurrentCombo()
    if not FileSystem.FileExists(INI_PATH) then return nil end
    local content = FileSystem.ReadFile(INI_PATH)
    if not content then return nil end
    for line in content:gmatch("[^\r\n]+") do
        local t = trim(line)
        if t ~= "" and t:sub(1, 1) ~= ";" and t:sub(1, 1) ~= "#" then
            local v = t:match("^[Cc][Oo][Mm][Bb][Oo]%s*=%s*(.-)%s*$")
            if v and v ~= "" then return v end
        end
    end
    return nil
end

local function loadLanguage()
    if not FileSystem.FileExists(LANG_PATH) then return "en" end
    local content = FileSystem.ReadFile(LANG_PATH)
    if not content then return "en" end
    for line in content:gmatch("[^\r\n]+") do
        local t = trim(line)
        if t ~= "" and t:sub(1, 1) ~= ";" and t:sub(1, 1) ~= "#" then
            local v = t:match("^[Ll][Aa][Nn][Gg]%s*=%s*(.-)%s*$")
            if v and v ~= "" then
                v = string.lower(v)
                if STRINGS[v] then return v end
            end
        end
    end
    return "en"
end

local function saveLanguage(code)
    local text = "; T240Combo - script language\r\n" ..
                 "; Valores / Values: " .. table.concat(LANG_ORDER, " ") .. "\r\n" ..
                 "lang=" .. code .. "\r\n"
    return FileSystem.WriteFile(LANG_PATH, text) ~= false
end

local function saveCombo(L, combo)
    local text = "; t240.ini - combinacion de botones de t240.xex\r\n" ..
                 "; Generado por el script T240Combo de Aurora\r\n" ..
                 "combo=" .. combo .. "\r\n"
    if FileSystem.WriteFile(INI_PATH, text) == false then
        Script.ShowMessageBox(L.error_title, string.format(L.write_error, INI_PATH), L.ok)
        return false
    end
    Script.ShowMessageBox(
        L.saved_title,
        string.format(L.saved_body, combo),
        L.ok
    )
    return true
end

local function detectCombo(L)
    -- v3.2: t240.xex escucha el mando y devuelve la combinacion en
    -- Hdd1:\t240_learn.txt. Aqui solo se coordina la peticion.
    if FileSystem.FileExists(LEARN_RESULT) then
        FileSystem.DeleteFile(LEARN_RESULT)
    end
    if FileSystem.FileExists(LEARN_TRIGGER) then
        FileSystem.DeleteFile(LEARN_TRIGGER)
    end
    if FileSystem.WriteFile(LEARN_TRIGGER, "; T240Combo\r\nlearn=1\r\n") == false then
        Script.ShowMessageBox(L.error_title, string.format(L.write_error, LEARN_TRIGGER), L.ok)
        return false
    end

    -- El plugin responde learn=2 cuando ya esta escuchando.
    local armed = false
    for i = 1, 20 do
        Thread.Sleep(250)
        if FileSystem.FileExists(LEARN_TRIGGER) then
            local content = FileSystem.ReadFile(LEARN_TRIGGER)
            if content then
                for line in content:gmatch("[^\r\n]+") do
                    if trim(line):match("^[Ll][Ee][Aa][Rr][Nn]%s*=%s*2") then
                        armed = true
                        break
                    end
                end
            end
            if armed then break end
        end
    end
    if not armed then
        if FileSystem.FileExists(LEARN_RESULT) then FileSystem.DeleteFile(LEARN_RESULT) end
        if FileSystem.FileExists(LEARN_TRIGGER) then FileSystem.DeleteFile(LEARN_TRIGGER) end
        -- El plugin pudo quitar el testigo al agotar su propio tiempo.
        Script.ShowMessageBox(L.detect_not_ready_title, L.detect_not_ready_body, L.ok)
        return false
    end

    local go = Script.ShowMessageBox(L.detect_title, L.detect_prompt, L.ok, L.cancel)
    if not go or go.Canceled or go.Button ~= 1 then
        if FileSystem.FileExists(LEARN_RESULT) then FileSystem.DeleteFile(LEARN_RESULT) end
        if FileSystem.FileExists(LEARN_TRIGGER) then FileSystem.DeleteFile(LEARN_TRIGGER) end
        return false
    end

    Script.SetStatus(L.detect_listening)
    local combo = nil
    for i = 1, 120 do
        Thread.Sleep(250)
        if FileSystem.FileExists(LEARN_RESULT) then
            local content = FileSystem.ReadFile(LEARN_RESULT)
            if content then
                for line in content:gmatch("[^\r\n]+") do
                    local v = trim(line):match("^[Cc][Oo][Mm][Bb][Oo]%s*=%s*(.-)%s*$")
                    if v and v ~= "" then
                        combo = normalizeCombo(v)
                        if combo then break end
                    end
                end
            end
            if combo then break end
        end
    end
    Script.SetStatus("")

    if FileSystem.FileExists(LEARN_RESULT) then FileSystem.DeleteFile(LEARN_RESULT) end
    if FileSystem.FileExists(LEARN_TRIGGER) then FileSystem.DeleteFile(LEARN_TRIGGER) end

    if not combo then
        Script.ShowMessageBox(L.detect_timeout_title, L.detect_timeout_body, L.ok)
        return false
    end
    return saveCombo(L, combo)
end

local function pickPreset(L)
    local ret = Script.ShowPopupList(L.preset_title, "", PRESETS)
    if not ret or ret.Canceled or not ret.Selected then return false end
    local combo = PRESETS[ret.Selected.Key]
    if not combo then return false end
    return saveCombo(L, combo)
end

local function createCustom(L, current)
    local defaultInput = normalizeCombo(current or "") or current or DEFAULT_COMBO

    while true do
        local ret = Script.ShowKeyboard(
            L.custom_title,
            L.custom_prompt,
            defaultInput,
            0
        )
        if not ret or ret.Canceled then return false end

        local raw = ret.Buffer or ""
        local combo, err, tok = normalizeCombo(raw)
        if not combo then
            local msg
            if err == "empty" then
                msg = L.empty_input
            else
                msg = string.format(L.invalid_button, tok or "")
            end
            msg = msg .. "\n\n" .. L.valid_buttons .. "\n" .. L.sep_hint
            local e = Script.ShowMessageBox(L.invalid_title, msg, L.fix, L.cancel)
            if not e or e.Canceled or e.Button ~= 1 then return false end
            defaultInput = raw
        else
            local show = current or (DEFAULT_COMBO .. L.default_suffix)
            local chk = Script.ShowMessageBox(
                L.confirm_title,
                string.format(L.confirm_body, show, combo),
                L.save,
                L.change
            )
            if not chk or chk.Canceled then return false end
            if chk.Button == 1 then
                return saveCombo(L, combo)
            end
            defaultInput = combo
        end
    end
end

local function pickLanguage(L, lang)
    local list = {}
    for i, code in ipairs(LANG_ORDER) do
        list[i] = LANG_NAMES[code] or code
    end
    local ret = Script.ShowPopupList(L.lang_title, "", list)
    if not ret or ret.Canceled or not ret.Selected then return nil end
    local code = LANG_ORDER[ret.Selected.Key]
    if not code or code == lang then return nil end
    if not saveLanguage(code) then
        local NL = STRINGS[code] or STRINGS.en
        Script.ShowMessageBox(NL.error_title, string.format(NL.write_error, LANG_PATH), NL.ok)
        return nil
    end
    return code
end

function main()
    local lang = loadLanguage()
    while true do
        local L = STRINGS[lang] or STRINGS.en
        local current = readCurrentCombo()
        local show = current or (DEFAULT_COMBO .. L.default_suffix)
        local menu = {
            L.menu_preset,
            L.menu_detect,
            L.menu_custom,
            string.format(L.menu_language, LANG_NAMES[lang] or "English"),
        }
        local ret = Script.ShowPopupList(string.format(L.title_combo, show), "", menu)
        if not ret or ret.Canceled or not ret.Selected then return end

        local key = ret.Selected.Key
        if key == 1 then
            if pickPreset(L) then return end
        elseif key == 2 then
            if detectCombo(L) then return end
        elseif key == 3 then
            if createCustom(L, current) then return end
        elseif key == 4 then
            local newLang = pickLanguage(L, lang)
            if newLang then lang = newLang end
        end
    end
end
