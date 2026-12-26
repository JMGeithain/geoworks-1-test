; SPDX-License-Identifier: MIT
; report.inc - value builder and the report (pages 0-5, 9) from the detected
; values and GEOS.INI. Rebuilt for every painting (fast).

; Lesefuehrung durch diese Datei (deutsche Erklaerungen, Code unveraendert):
;   1. Tabellen und Makros: kurze Schreibweisen fuer Ueberschrift und Zeile.
;   2. Wertbauer v_*: haengt Textstuecke und Zahlen an den Wert L_VAL an.
;   3. Berichtssaetze r_*: legt fertige Zeilen im Puffer L_REP ab.
;   4. Bausteine v_*name/v_*ver: wiederkehrende Werte mehrerer Seiten.
;   5. build_report: stellt die Seiten 0 bis 5 und (ueber sound_rows
;      in sound.inc) die Klangseite 9 aus den erkannten Werten zusammen.
; Die Erkennung selbst steht in sysinfo.inc, das Lesen der GEOS.INI in
; ini.inc, die sichtbaren Texte in texts.inc (erzeugt) und das Zeichnen
; der Saetze in gwtest.nasm/output.inc. Hier wird nichts erkannt und
; nichts gezeichnet: Diese Datei formt nur Werte zu lesbaren Zeilen.
; Wichtiges Zusammenspiel: Jeder Wert wird erst in L_VAL aufgebaut und
; dann mit ROW/r_row als Satz abgelegt; r_row leert L_VAL danach wieder.
; Darum darf zwischen dem Aufbau eines Werts und seinem ROW kein
; anderer Wert angefangen werden, sonst ueberschreibt er den ersten.
; Die Wertbauer-Routinen erhalten die Register (Kopf unten), damit
; build_report Werte aus Registern ueber mehrere Aufrufe halten kann;
; ES wird dagegen fast ueberall frisch auf den Zustandsblock gesetzt,
; weil Aufrufer ES fuer andere Segmente benutzt haben koennen.
; tab_names: Reiterbeschriftungen der zehn Seiten 0 bis 9 in der
; Reihenfolge, in der gwtest.nasm sie zeichnet und per Taste waehlt.
; foot_texts: Fusszeile je Seite; Seiten 1 bis 4 teilen sich f_p1,
; weil dort dieselben Roll- und Messtasten gelten. Die beiden letzten
; Eintraege gehoeren zu den Hilfeseiten jenseits der zehn Reiter.
tab_names:  dw t_p0,t_p1,t_p2,t_p3,t_p4,t_p5,t_p6,t_p7,t_p8,t_p9
foot_texts: dw f_p0,f_p1,f_p1,f_p1,f_p1,f_p5,f_p6,f_p7,f_p8,f_p9,f_help,f_help

; Die Makros ersparen in build_report das staendige Laden von SI:
; HEAD nimmt eine Ueberschrift, ROW eine Beschriftung zum Wert, der
; schon in L_VAL steht, VS haengt eine feste Zeichenkette an den Wert
; (SI des Aufrufers bleibt erhalten, weil VS es auf den Stapel legt),
; und INIROW liest erst einen GEOS.INI-Wert in L_VAL und legt ihn
; dann unter der Beschriftung ab. INIROW ist also die Kurzform fuer
; die vielen Geraete- und Treiberzeilen der Seiten 2 bis 4.
%macro HEAD 1
 mov si,%1
 call r_head
%endmacro
%macro ROW 1                      ; label; value is in L_VAL
 mov si,%1
 call r_row
%endmacro
%macro VS 1
 push si
 mov si,%1
 call v_s
 pop si
%endmacro
%macro INIROW 3                   ; label, section, key
 mov si,%2
 mov bx,%3
 call ini_get_or_dash
 mov si,%1
 call r_row
%endmacro

; Der Wertbauer arbeitet auf L_VAL, einem 256-Byte-Feld im
; Zustandsblock (Segment in V_LSEG, Offset L_VAL). L_VP zeigt auf
; die naechste freie Stelle; die Zeichenkette ist immer mit einer
; Null abgeschlossen, damit r_row sie ohne Laenge kopieren kann.
; Die Grenze 250 in v_c laesst Luft fuer die Abschlussnull und dafuer,
; dass ein zu langer Wert still abgeschnitten statt ueber das Feld
; hinaus geschrieben wird. Woher genau 250 stammt, ist nicht weiter
; belegt; es ist die Reserve innerhalb der 256 Bytes aus gwtest.nasm.
; ----------------------------------------------------------------------
; value builder: L_VAL with write pointer L_VP. All registers kept.
; ----------------------------------------------------------------------
; v_reset: Wert leeren. Schreibzeiger zurueck an den Anfang und dort
; gleich die Abschlussnull setzen, damit auch ein leerer Wert als
; gueltige leere Zeichenkette gelesen werden kann.
v_reset:
 push es
 mov es,[V_LSEG]
 mov word [es:L_VP],L_VAL
 mov byte [es:L_VAL],0
 pop es
 ret
; v_c: ein Zeichen aus AL anhaengen. Ist das Feld voll, wird das
; Zeichen verworfen statt einen Fehler zu melden: Ein abgeschnittener
; Bericht ist besser als ein Absturz beim Zeichnen. DI und ES werden
; gerettet, weil Schleifen in den Aufrufern sie weiterbenutzen.
v_c:                              ; AL
 push di
 push es
 mov es,[V_LSEG]
 mov di,[es:L_VP]
 cmp di,L_VAL+250
 jae .f
 mov [es:di],al
 inc di
 mov byte [es:di],0
 mov [es:L_VP],di
.f:
 pop es
 pop di
 ret
; v_s: nullabgeschlossene Zeichenkette aus dem Codesegment (CS:SI)
; Zeichen fuer Zeichen ueber v_c anhaengen. So greifen alle festen
; Texte zu, die in dieser Datei oder in texts.inc im Code stehen.
; AX und SI bleiben erhalten, damit der Aufrufer danach weiterzaehlen
; oder dieselbe Zeichenkette noch einmal verwenden kann.
v_s:                              ; CS:SI
 push ax
 push si
.l:
 mov al,[cs:si]
 or al,al
 jz .e
 call v_c
 inc si
 jmp .l
.e:
 pop si
 pop ax
 ret
; v_ls: wie v_s, aber die Zeichenkette liegt im Zustandsblock (ES:SI).
; Dort stehen die erkannten Texte wie BIOS-Kennung, CPUID-Hersteller
; oder Umgebungsvariablen, die sysinfo.inc dorthin kopiert hat.
; Der Unterschied ist nur das Segment; die Null beendet auch hier.
v_ls:                             ; state block:SI
 push ax
 push si
 push es
 mov es,[V_LSEG]
.l:
 mov al,[es:si]
 or al,al
 jz .e
 call v_c
 inc si
 jmp .l
.e:
 pop es
 pop si
 pop ax
 ret
; v_sp: ein Leerzeichen anhaengen. Kleine Routine, weil fast jeder
; zusammengesetzte Wert (Zahl, Einheit, Klammer) sie braucht und
; AL des Aufrufers dabei nicht verloren gehen darf.
v_sp:
 push ax
 mov al,' '
 call v_c
 pop ax
 ret
; v_n: AX als Dezimalzahl ohne Tausenderpunkte anhaengen.
; Verfahren: wiederholt durch 10 teilen; die Reste fallen in
; umgekehrter Reihenfolge an (Einer zuerst) und werden deshalb auf
; den Stapel gelegt und danach rueckwaerts als Ziffern ausgegeben.
; Die Null ergibt eine einzige Ziffer, weil die Schleife erst nach
; dem ersten Teilen prueft, ob noch etwas uebrig ist.
v_n:                              ; AX unsigned, no thousands dots
 push ax
 push bx
 push cx
 push dx
 xor cx,cx
 mov bx,10
.d:
 xor dx,dx
 div bx
 push dx
 inc cx
 or ax,ax
 jnz .d
.o:
 pop ax
 add al,'0'
 call v_c
 loop .o
 pop dx
 pop cx
 pop bx
 pop ax
 ret
; v_n2: AX immer zweistellig ausgeben, etwa Tag, Monat oder Minuten.
; Teilen durch 10 liefert Zehner in AL und Einer in AH; beide werden
; mit einem Schritt in Ziffern verwandelt und nacheinander angehaengt.
; Werte ueber 99 sind hier nicht vorgesehen; die Aufrufer geben nur
; Datums- und Zeitteile oder zweistellige Versionsreste herein.
v_n2:                             ; AX as two digits
 push ax
 push bx
 mov bl,10
 div bl
 add ax,'00'
 call v_c
 mov al,ah
 call v_c
 pop bx
 pop ax
 ret
; v_dec1: AX enthaelt den zehnfachen Wert und wird als Zahl mit
; einer Nachkommastelle ausgegeben (zum Beispiel 25 als 2,5).
; So kommt der Bericht ohne Gleitkomma aus: Gemessen und gerechnet
; wird ganzzahlig in Zehnteln, nur die Anzeige setzt das Komma.
; DEC_SEP ist je nach Sprache Komma oder Punkt (gwtest.nasm).
; Der ganzzahlige Teil geht durch v_nt, damit auch grosse Werte
; ihre Tausenderpunkte bekommen.
v_dec1:                           ; AX = value * 10 -> "x,y"
 push ax
 push bx
 push dx
 xor dx,dx
 mov bx,10
 div bx
 push dx
 xor dx,dx
 call v_nt
 mov al,DEC_SEP
 call v_c
 pop ax
 add al,'0'
 call v_c
 pop dx
 pop bx
 pop ax
 ret
; v_hex: AX als Hexadezimalzahl mit CL Stellen ausgeben, von der
; hoechsten Stelle abwaerts. Jede Stelle wird durch Schieben an
; die Einerposition gebracht und mit 15 maskiert; ab Wert 10 wird
; statt einer Ziffer ein Buchstabe ab A ausgegeben (plus 7 springt
; ueber die Zeichen zwischen 9 und A). CL bestimmt, ob zum Beispiel
; ein Byte als zwei oder ein Wort als vier Stellen erscheint.
v_hex:                            ; AX, CL digits
 push ax
 push bx
 push cx
 push dx
 mov dx,ax
 mov ch,cl
.d:
 dec ch
 js .e
 mov ax,dx
 push cx
 mov cl,ch
 shl cl,1
 shl cl,1
 shr ax,cl
 pop cx
 and al,15
 add al,'0'
 cmp al,'9'
 jbe .o
 add al,7
.o:
 call v_c
 jmp .d
.e:
 pop dx
 pop cx
 pop bx
 pop ax
 ret
; v_hexh: wie v_hex, aber mit angehaengtem h, wie es in der
; DOS-Welt fuer Hexadezimalwerte ueblich ist (etwa 3F8h fuer COM1).
v_hexh:                           ; "xxxxh"
 call v_hex
 push ax
 mov al,'h'
 call v_c
 pop ax
 ret
; div32_10: 32-Bit-Wert DX:AX durch 10 teilen, Rest in BX.
; Der 8086 kann nur 16 Bit auf einmal teilen, darum erst das hohe
; Wort teilen, dessen Rest als Anfang des niedrigen Teils mitnehmen
; und dann das niedrige Wort teilen. BX dient als Zwischenspeicher,
; damit AX und DX am Ende den Quotienten in der richtigen Lage haben.
; DX:AX / 10 -> DX:AX, remainder BX
div32_10:
 push cx
 mov cx,10
 mov bx,ax
 mov ax,dx
 xor dx,dx
 div cx
 xchg ax,bx
 div cx
 xchg dx,bx
 pop cx
 ret
; v_nt: DX:AX als Dezimalzahl mit Tausenderpunkten anhaengen.
; Wie v_n werden die Ziffern erst rueckwaerts auf den Stapel gelegt;
; beim Ausgeben zaehlt CX mit, wie viele Ziffern noch folgen. Ist
; diese Zahl durch 3 teilbar und nicht null, gehoert an diese Stelle
; ein Tausendertrenner (THOU_SEP, sprachabhaengig Punkt oder Komma).
; Die 32-Bit-Breite braucht der Bericht fuer Speicher- und
; Plattenangaben, die ueber 65535 hinausgehen koennen.
v_nt:                             ; DX:AX unsigned, with thousands dots
 push ax
 push bx
 push cx
 push dx
 push si
 xor cx,cx
.d:
 call div32_10
 push bx
 inc cx
 mov si,ax
 or si,dx
 jnz .d
.o:
 pop ax
 add al,'0'
 call v_c
 dec cx
 jz .e
 mov ax,cx
 mov bl,3
 div bl
 or ah,ah
 jnz .o
 mov al,THOU_SEP
 call v_c
 jmp .o
.e:
 pop si
 pop dx
 pop cx
 pop bx
 pop ax
 ret
; v_kb: Speicherangabe in KB ausgeben und, wenn es sich lohnt,
; den MB-Wert in Klammern dahinter setzen, etwa 8192 KB (8,0 MB).
; Unter 1024 KB bleibt es bei der KB-Angabe. Die Zehntel-MB werden
; ganzzahlig gerechnet: ganze MB durch zehnmaliges Schieben (Teilen
; durch 1024), der Rest unter einem MB mal 10 durch 1024 gibt die
; Nachkommastelle; beides zusammen ist der Zehnfachwert fuer v_dec1.
; Die Schranken (DX muss nach dem Schieben null sein, hoechstens
; 6000 MB) verhindern, dass ein unsinniger oder zu grosser Wert
; eine falsche Klammerangabe erzeugt; dann steht nur die KB-Zahl da.
; Warum die Grenze bei 6000 liegt, ist im Code nicht belegt; sie
; haelt den Zehnfachwert sicher im 16-Bit-Bereich.
v_kb:                             ; DX:AX KB -> "n KB (x,y MB)"
 push ax
 push bx
 push cx
 push dx
 call v_nt
 VS v_kb_s
 or dx,dx
 jnz .mb
 cmp ax,1024
 jb .e
.mb:
 mov bx,ax
 and bx,1023                      ; KB below a full MB
 mov cx,10
.q:
 shr dx,1
 rcr ax,1
 loop .q                          ; AX = whole MB
 or dx,dx
 jnz .e
 cmp ax,6000
 ja .e
 push ax
 mov ax,bx
 mov cx,10
 mul cx
 mov cx,1024
 div cx                           ; tenth of a MB
 mov bx,ax
 pop ax
 mov cx,10
 mul cx
 add ax,bx
 push ax
 mov al,' '
 call v_c
 mov al,'('
 call v_c
 pop ax
 call v_dec1
 VS v_mb_s
 mov al,')'
 call v_c
.e:
 pop dx
 pop cx
 pop bx
 pop ax
 ret
; Die Einheiten stehen als eigene Zeichenketten hier, weil sie an
; vielen Stellen gebraucht werden und VS sie direkt anhaengen kann.
v_kb_s: db ' KB',0
v_mb_s: db ' MB',0

; Berichtssaetze: Der fertige Bericht ist eine Folge von Saetzen im
; Puffer L_REP (REP_MAX Bytes im Zustandsblock). Jeder Satz beginnt
; mit Seitenzahl und Art (0 Zeile, 1 Ueberschrift), dann folgen die
; Beschriftung und der Wert, jeweils nullabgeschlossen. Das Byte FFh
; markiert das Ende der Folge; die Anzeige in gwtest.nasm laeuft die
; Saetze durch und zeigt nur die der aktuellen Seite.
; Dieses Zwischenformat trennt Aufbau und Zeichnen: build_report
; laeuft bei jedem Zeichnen neu, die Anzeige muss aber nur Saetze
; lesen und kennt keine einzige Erkennungs- oder Formatierungsregel.
; ----------------------------------------------------------------------
; report records: page, kind (0 row, 1 heading), label NUL, value NUL
; ----------------------------------------------------------------------
; r_begin: Bericht neu anfangen. Schreibzeiger an den Pufferanfang,
; dort gleich das Endemarken-Byte FFh setzen (leerer Bericht) und
; den Wert leeren, damit kein Rest der vorigen Seite uebrig bleibt.
r_begin:
 mov es,[V_LSEG]
 mov word [es:L_RP],L_REP
 mov byte [es:L_REP],0xff
 call v_reset
 ret
; r_page: Seite festlegen, zu der die folgenden Saetze gehoeren.
; build_report ruft das vor jedem Seitenblock auf; r_head und r_row
; stempeln diese Seitenzahl in jeden Satz, den sie ablegen.
r_page:                           ; AL
 mov es,[V_LSEG]
 mov [es:L_RPG],al
 ret
; r_head: Ueberschrift als Satz ablegen. Vorher wird geprueft, ob
; noch genug Platz im Puffer ist (Reserve 200 Bytes); wenn nicht,
; wird der Satz still ausgelassen, statt den Puffer zu sprengen.
; Die Reserve ist grosszuegig fuer Ueberschrift plus Marken; ihre
; genaue Herkunft ist nicht belegt. Nach der Beschriftung steht ein
; leerer Wert, damit Ueberschriften dasselbe Satzformat haben wie
; Zeilen und die Anzeige keinen Sonderfall braucht.
; Am Ende wird L_VAL geleert, auch wenn nichts abgelegt wurde:
; So startet jeder Wert nach einer Ueberschrift bei null.
r_head:                           ; CS:SI
 push ax
 push di
 push si
 push es
 mov es,[V_LSEG]
 mov di,[es:L_RP]
 cmp di,L_REP+REP_MAX-200
 jae .f
 mov al,[es:L_RPG]
 mov [es:di],al
 mov byte [es:di+1],1
 add di,2
.c:
 mov al,[cs:si]
 mov [es:di],al
 inc si
 inc di
 or al,al
 jnz .c
 mov byte [es:di],0
 inc di
 mov byte [es:di],0xff
 mov [es:L_RP],di
.f:
 pop es
 pop si
 pop di
 pop ax
 call v_reset
 ret
; r_row: Zeile aus Beschriftung (CS:SI) und dem aufgebauten Wert
; L_VAL als Satz ablegen. Die Platzreserve ist mit 300 Bytes
; groesser als bei Ueberschriften, weil der Wert bis zu 250 Zeichen
; lang sein darf. Beschriftung und Wert werden mit ihrer Null
; kopiert, danach die Endemarke FFh gesetzt und der Schreibzeiger
; hinter den Satz gestellt, wo der naechste Satz beginnt.
; Auch hier wird L_VAL in jedem Fall geleert, selbst wenn der Satz
; wegen Platzmangel ausfiel; sonst wuerde der naechste Wert auf dem
; alten aufbauen und zwei Zeilen vermischen.
r_row:                            ; CS:SI label, L_VAL value
 push ax
 push di
 push si
 push es
 mov es,[V_LSEG]
 mov di,[es:L_RP]
 cmp di,L_REP+REP_MAX-300
 jae .f
 mov al,[es:L_RPG]
 mov [es:di],al
 mov byte [es:di+1],0
 add di,2
.c:
 mov al,[cs:si]
 mov [es:di],al
 inc si
 inc di
 or al,al
 jnz .c
 mov si,L_VAL
.v:
 mov al,[es:si]
 mov [es:di],al
 inc si
 inc di
 or al,al
 jnz .v
 mov byte [es:di],0xff
 mov [es:L_RP],di
.f:
 pop es
 pop si
 pop di
 pop ax
 call v_reset
 ret

; Bausteine fuer mehrere Seiten: Jeder haengt genau einen Wert an
; L_VAL an und legt selbst keinen Satz ab; welche Beschriftung und
; Seite dazu gehoeren, entscheidet der Aufrufer in build_report.
; Fehlende Erkennung wird hier schon in einen lesbaren Ersatz
; verwandelt (Strich, nein, nicht gemessen), damit build_report
; keine Fehlerfaelle mehr unterscheiden muss.
; ----------------------------------------------------------------------
; pieces used on several pages
; ----------------------------------------------------------------------
; v_cpuname: Prozessorname anhaengen. Mit CPUID entscheidet die
; Familie: bis 4 der 486er-Name, 5 der Pentium-Name, darueber der
; 686er-Name und ab Familie 15 der spaetere Name. Ohne CPUID steht
; in H_CPU die erkannte Stufe 0 bis 4 und waehlt ueber cpu_names.
; Die Namen selbst stehen in texts.inc; hier steht nur die Auswahl.
v_cpuname:
 mov es,[V_LSEG]
 mov ax,[es:H_CPU]
 cmp word [es:H_CPUID],0
 je .nocpuid
 mov bx,[es:H_FAM]
 mov si,v_cpu4
 cmp bx,4
 jbe .s
 mov si,v_cpu5
 cmp bx,5
 je .s
 mov si,v_cpu6
 cmp bx,15
 jb .s
 mov si,v_cpu15
 jmp .s
.nocpuid:
 mov bx,ax
 shl bx,1
 mov si,[cs:cpu_names+bx]
.s:
 call v_s
 ret
cpu_names: dw v_cpu0,v_cpu1,v_cpu2,v_cpu3,v_cpu4

; v_emuname: Name des erkannten Emulators oder der Hinweis, dass
; keiner erkannt wurde. H_EMUN zeigt auf den Namen im Codesegment,
; darum geht er durch v_s und nicht durch v_ls.
v_emuname:
 mov es,[V_LSEG]
 cmp word [es:H_EMU],0
 jne .k
 VS v_noemu
 ret
.k:
 mov si,[es:H_EMUN]
 call v_s
 ret

; v_speed: Geschwindigkeitsindex als Zehntelwert mit Einheit.
; H_SPD sagt, ob ueberhaupt gemessen wurde; ohne Messung steht
; statt einer erfundenen Zahl der Hinweis nicht gemessen da.
v_speed:
 mov es,[V_LSEG]
 cmp word [es:H_SPD],0
 jne .k
 VS v_notm
 ret
.k:
 mov ax,[es:H_SPDIX]
 call v_dec1
 call v_sp
 VS v_xt
 ret

; v_ram: Arbeitsspeicher als konventioneller Speicher plus, falls
; vorhanden, Erweiterungsspeicher laut CMOS. Die beiden Teile
; bleiben getrennt beschriftet, weil sie aus verschiedenen Quellen
; stammen und sich nicht immer zur eingebauten Menge addieren.
v_ram:
 mov es,[V_LSEG]
 mov ax,[es:H_CONV]
 xor dx,dx
 call v_nt
 VS v_kb_s
 call v_sp
 VS v_conv
 mov es,[V_LSEG]
 mov ax,[es:H_CMOS]
 or ax,ax
 jz .r
 mov al,' '
 call v_c
 mov al,'+'
 call v_c
 call v_sp
 mov es,[V_LSEG]
 mov ax,[es:H_CMOS]
 xor dx,dx
 call v_nt
 VS v_kb_s
 call v_sp
 VS v_ext
.r:
 ret

; v_resolution: Aufloesung als Breite mal Hoehe. Ohne gueltige
; Modusinformation (H_MIOK null) steht nur ein Strich da, statt
; Nullen als Aufloesung auszugeben.
v_resolution:
 mov es,[V_LSEG]
 cmp word [es:H_MIOK],0
 jne .k
 VS s_dash
 ret
.k:
 mov ax,[es:H_XRES]
 call v_n
 VS s_times
 mov es,[V_LSEG]
 mov ax,[es:H_YRES]
 call v_n
 ret
s_times: db ' x ',0

; v_depth: Farbtiefe in Bit und, bis 24 Bit, die Zahl der Farben
; als 2 hoch Bit in Klammern. Die Potenz wird durch wiederholtes
; Verdoppeln in DX:AX gerechnet, weil 2 hoch 24 nicht in ein
; 16-Bit-Register passt. Ueber 24 Bit bleibt die Klammer weg;
; dort waere die Farbzahl fuer den Bericht nicht mehr sinnvoll.
v_depth:                          ; "16 Bit (65.536 Farben)"
 mov es,[V_LSEG]
 mov cx,[es:H_BPP]
 jcxz .r
 mov ax,cx
 call v_n
 call v_sp
 VS v_bit
 cmp cx,24
 ja .r
 mov al,' '
 call v_c
 mov al,'('
 call v_c
 mov ax,1
 xor dx,dx
.p:
 shl ax,1
 rcl dx,1
 loop .p
 call v_nt
 call v_sp
 VS v_colors
 mov al,')'
 call v_c
.r:
 ret

; v_dosver: DOS-Version und Hersteller. Die Version kommt als
; Haupt- und Unterzahl; das OEM-Byte entscheidet den Namen:
; FFh MS-DOS, 0 PC DOS, EEh DR-DOS, FDh FreeDOS. Unbekannte
; OEM-Bytes werden ehrlich als OEM plus Hexwert gezeigt, statt
; einen Namen zu raten.
v_dosver:
 mov es,[V_LSEG]
 mov al,[es:H_DOSV]
 xor ah,ah
 call v_n
 mov al,'.'
 call v_c
 mov al,[es:H_DOSV+1]
 xor ah,ah
 call v_n2
 call v_sp
 mov al,[es:H_DOSOEM]
 mov si,v_msdos
 cmp al,0xff
 je .s
 mov si,v_pcdos
 cmp al,0
 je .s
 mov si,v_drdos
 cmp al,0xee
 je .s
 mov si,v_freedos
 cmp al,0xfd
 je .s
 VS v_oem
 call v_sp
 xor ah,ah
 mov cl,2
 call v_hexh
 ret
.s:
 call v_s
 ret

; v_geosver: GeoWorks-Version aus der GEOS.INI holen (Abschnitt
; welcome, Schluessel versiontext). ini_get_or_dash setzt einen
; Strich, wenn der Eintrag fehlt; hier ist also nichts zu rechnen.
v_geosver:
 mov si,s_swelcome
 mov bx,s_kversion
 call ini_get_or_dash
 ret

; v_datetime: Datum und Uhrzeit aus den erkannten Werten formen.
; Der Wochentag kommt als zwei Buchstaben aus v_days (texts.inc),
; aber nur bei gueltigem Wert 0 bis 6; sonst faellt er einfach weg.
; Die Reihenfolge von Tag und Monat haengt an der Sprache: englisch
; Monat/Tag/Jahr mit Schraegstrichen, deutsch Tag.Monat.Jahr.
; Stunde, Minute und Sekunde stehen in H_HM/H_SEC jeweils im
; hoeheren Byte zuerst; darum wird dort das Byte mit +1 gelesen.
v_datetime:
 mov es,[V_LSEG]
 mov bx,[es:H_WD]
 cmp bx,6
 ja .nd
 shl bx,1
 mov al,[cs:v_days+bx]
 call v_c
 mov al,[cs:v_days+bx+1]
 call v_c
 call v_sp
.nd:
%ifdef LANG_EN
 mov al,[es:H_MD+1]               ; month/day/year
 xor ah,ah
 call v_n2
 mov al,'/'
 call v_c
 mov al,[es:H_MD]
 xor ah,ah
 call v_n2
 mov al,'/'
 call v_c
%else
 mov al,[es:H_MD]                 ; day
 xor ah,ah
 call v_n2
 mov al,'.'
 call v_c
 mov al,[es:H_MD+1]
 xor ah,ah
 call v_n2
 mov al,'.'
 call v_c
%endif
 mov ax,[es:H_YEAR]
 call v_n
 mov al,','
 call v_c
 call v_sp
 mov al,[es:H_HM+1]
 xor ah,ah
 call v_n2
 mov al,':'
 call v_c
 mov al,[es:H_HM]
 xor ah,ah
 call v_n2
 mov al,':'
 call v_c
 mov al,[es:H_SEC+1]
 xor ah,ah
 call v_n2
 call v_sp
 VS v_uhr
 ret

; v_ops: Messwert je Sekunde anhaengen (Zahl plus Einheit).
; Die Leistungsseite benutzt das fuer alle Grafik- und
; Speichermessungen, damit die Einheit ueberall gleich lautet.
v_ops:                            ; AX per second
 xor dx,dx
 call v_nt
 call v_sp
 VS v_persec
 ret

; build_report: den ganzen Bericht neu zusammenstellen. Aufgerufen
; wird das vor jedem Zeichnen, darum darf hier nichts langsam sein
; und nichts erkannt werden; gelesen werden nur die Werte, die
; sysinfo.inc schon in den Zustandsblock gelegt hat, plus die
; GEOS.INI ueber ini.inc. L_LBLW ist die Breite der Beschriftungs-
; spalte in Punkten; 215 ist ein von Hand gewaehltes Layoutmass,
; dessen genaue Herkunft im Code nicht belegt ist.
; Lesart jeder Zeile unten: erst Wert in L_VAL aufbauen (v_* oder
; INIROW), dann mit ROW unter seiner Beschriftung ablegen.
; Seitenwechsel stehen als r_page mit der Seitenzahl; die Anzeige
; zeigt danach nur die Saetze dieser Seite. Seite 6 bis 8 (Grafik,
; Eingabe, Schriften) haben keine Berichtssaetze und werden in
; demo.inc/fonts.inc direkt gezeichnet; Seite 9 haengt am Ende
; ueber sound_rows aus sound.inc an.
; ----------------------------------------------------------------------
; build the report
; ----------------------------------------------------------------------
build_report:
 call r_begin
 mov es,[V_LSEG]
 mov word [es:L_LBLW],215
; Seite 0, Uebersicht: die wichtigsten Werte auf einen Blick.
; Reihenfolge: Rechner (Emulator), Prozessor, Koprozessor ja/nein,
; Geschwindigkeit, Speicher, Grafik, GeoWorks, DOS, Datum/Uhrzeit.
; Bei der Grafik kommt die Farbtiefe nur dazu, wenn sie erkannt
; wurde; sonst steht allein die Aufloesung in der Zeile.
; Der zweite Block zeigt die Fenstergroesse dieses Programms,
; damit man Bericht und Anzeige einander zuordnen kann.
 ; ================= page 0: overview =================
 mov al,0
 call r_page
 HEAD h_glance
 call v_emuname
 ROW l_machine
 call v_cpuname
 ROW l_cpu
 mov es,[V_LSEG]
 mov si,v_yes
 cmp word [es:H_FPU],0
 jne .f0
 mov si,v_no
.f0:
 call v_s
 ROW l_fpu
 call v_speed
 ROW l_speed
 call v_ram
 ROW l_ram
 call v_resolution
 mov es,[V_LSEG]
 cmp word [es:H_BPP],0
 je .g0
 VS s_commasp
 call v_depth
.g0:
 ROW l_gfx
 call v_geosver
 ROW l_geos
 call v_dosver
 ROW l_dos
 call v_datetime
 ROW l_date
 HEAD h_app
 mov ax,[V_VW]
 call v_n
 VS s_times
 mov ax,[V_VH]
 call v_n
 ROW l_wsize
; Seite 1, System: Prozessor im Detail, BIOS, Ausstattung, DOS.
; CPUID-Block nur, wenn CPUID vorhanden ist: Hersteller, Familie/
; Modell/Stufe und Bezeichnung. Die Bezeichnung beginnt oft mit
; Leerzeichen; die werden uebersprungen, damit die Zeile nicht
; eingerueckt aussieht. Fehlt die Bezeichnung, faellt nur diese
; Zeile weg, der Rest des Blocks bleibt.
; Beim Koprozessor kommt der Zusatz integriert dazu, wenn das
; Merkmalsbit in H_FEAT gesetzt ist (Koprozessor im Prozessor).
; Schleifen pro Sekunde stehen nur da, wenn gemessen wurde;
; der Geschwindigkeitsindex zeigt sonst nicht gemessen.
 ; ================= page 1: system =================
 mov al,1
 call r_page
 HEAD h_cpu
 call v_cpuname
 ROW l_type
 mov es,[V_LSEG]
 cmp word [es:H_CPUID],0
 je .nocpuid
 mov si,H_VENDOR
 call v_ls
 ROW l_vendor
 mov es,[V_LSEG]
 mov ax,[es:H_FAM]
 call v_n
 VS s_slash
 mov ax,[es:H_MOD]
 call v_n
 VS s_slash
 mov ax,[es:H_STEP]
 call v_n
 ROW l_fms
 mov es,[V_LSEG]
 cmp byte [es:H_BRAND],0
 je .nocpuid
 mov si,H_BRAND
.bsp:
 cmp byte [es:si],' '             ; brand strings often start with blanks
 jne .bs
 inc si
 jmp .bsp
.bs:
 call v_ls
 ROW l_brand
.nocpuid:
 mov es,[V_LSEG]
 mov si,v_yes
 cmp word [es:H_FPU],0
 jne .f1
 mov si,v_no
.f1:
 call v_s
 mov es,[V_LSEG]
 test byte [es:H_FEAT],1
 jz .f2
 VS s_commasp
 VS v_integr
.f2:
 ROW l_fpu
 mov es,[V_LSEG]
 cmp word [es:H_SPD],0
 je .ns
 mov ax,[es:H_LOOPLO]
 mov dx,[es:H_LOOPHI]
 call v_nt
 ROW l_loops
.ns:
 call v_speed
 ROW l_index
; BIOS-Block: Emulatorname, BIOS-Kennung (nur wenn vorhanden),
; BIOS-Datum und Modell-Byte. Das Modell-Byte wird als Hexwert
; plus Klarname gezeigt; die Namen stehen in mb_names fuer die
; Werte F8h bis FFh. Ausserhalb dieses Bereichs bleibt der erste
; Eintrag v_mb0 als ehrlicher Platzhalter stehen, statt einen
; falschen Rechnertyp zu behaupten.
 HEAD h_bios
 call v_emuname
 ROW l_emu
 mov es,[V_LSEG]
 cmp byte [es:H_BIOSS],0
 je .nb
 mov si,H_BIOSS
 call v_ls
 ROW l_bios
.nb:
 mov si,H_BDATE
 call v_ls
 ROW l_bdate
 mov es,[V_LSEG]
 mov ax,[es:H_MODB]
 push ax
 mov cl,2
 call v_hexh
 call v_sp
 mov al,'('
 call v_c
 pop ax
 mov si,v_mb0
 sub al,0xf8
 jb .mb
 cmp al,7
 ja .mb
 xor ah,ah
 mov bx,ax
 shl bx,1
 mov si,[cs:mb_names+bx]
.mb:
 call v_s
 mov al,')'
 call v_c
 ROW l_modb
; Ausstattung: Diskettenlaufwerke aus dem Geraetewort H_EQ. Bit 0
; sagt, ob ueberhaupt ein Laufwerk da ist; die Anzahl steht in den
; Bits 6 und 7 und ist um eins vermindert gespeichert, darum das
; Erhoehen nach dem Schieben. Festplattenzahl kommt fertig aus
; H_HDD. Serielle und parallele Schnittstellen listet v_ports mit
; ihren Adressen; die Tastatur ist erweitert (101 Tasten), wenn
; Bit 4 in H_KBD gesetzt ist, sonst die alte 84er-Tastatur.
 HEAD h_equip
 mov es,[V_LSEG]
 mov ax,[es:H_EQ]
 xor bx,bx
 test al,1
 jz .fl
 mov bl,al
 mov cl,6
 shr bl,cl
 inc bx
.fl:
 mov ax,bx
 call v_n
 ROW l_floppy
 mov es,[V_LSEG]
 mov ax,[es:H_HDD]
 call v_n
 ROW l_hdd
 mov bx,H_COM
 mov cx,4
 mov dl,'C'
 call v_ports
 ROW l_com
 mov bx,H_LPT
 mov cx,3
 mov dl,'L'
 call v_ports
 ROW l_lpt
 mov es,[V_LSEG]
 mov si,v_ext101
 test byte [es:H_KBD],0x10
 jnz .kb
 mov si,v_std84
.kb:
 call v_s
 ROW l_kbd
; DOS-Block: Version wie auf Seite 0, dazu die wahre Version,
; wenn DOS sie meldet (H_TRUEV ungleich null; Hauptzahl im
; hoeheren, Unterzahl im niedrigeren Byte). Aktuelles Laufwerk
; als Buchstabe, freier und gesamter Plattenplatz nur bei
; gueltiger Erkennung (H_DOK), sonst faellt die Zeile weg.
; Windows: 0 oder 80h heisst kein Windows; 1 und FFh stehen fuer
; Windows 2.x ohne genaue Unterzahl und werden als 2 gezeigt;
; sonst Haupt- und Unterzahl aus den beiden Bytes von H_WIN.
; COMSPEC und BLASTER kommen aus der Umgebung und zeigen ueber
; v_ls_or einen Ersatztext, wenn sie nicht gesetzt sind.
 HEAD h_dos
 call v_dosver
 ROW l_dosver
 mov es,[V_LSEG]
 mov ax,[es:H_TRUEV]
 or ax,ax
 jz .nt
 mov al,ah
 push ax
 mov al,[es:H_TRUEV]
 xor ah,ah
 call v_n
 mov al,'.'
 call v_c
 pop ax
 xor ah,ah
 call v_n2
 ROW l_truev
.nt:
 mov es,[V_LSEG]
 mov al,[es:H_DRV]
 add al,'A'
 call v_c
 mov al,':'
 call v_c
 ROW l_drive
 mov es,[V_LSEG]
 cmp word [es:H_DOK],0
 je .nd
 mov ax,[es:H_DFREE]
 mov dx,[es:H_DFREE+2]
 call v_kb
 call v_sp
 VS v_free
 call v_sp
 VS v_of
 call v_sp
 mov es,[V_LSEG]
 mov ax,[es:H_DTOT]
 mov dx,[es:H_DTOT+2]
 call v_kb
 ROW l_space
.nd:
 mov es,[V_LSEG]
 mov ax,[es:H_WIN]
 mov si,v_winno
 or al,al
 jz .w0
 cmp al,0x80
 je .w0
 VS v_win
 call v_sp
 mov es,[V_LSEG]
 mov ax,[es:H_WIN]
 cmp al,1
 je .w2
 cmp al,0xff
 je .w2
 push ax
 xor ah,ah
 call v_n
 mov al,'.'
 call v_c
 pop ax
 mov al,ah
 xor ah,ah
 call v_n2
 jmp .w1
.w2:
 mov al,'2'
 call v_c
 jmp .w1
.w0:
 call v_s
.w1:
 ROW l_windows
 mov si,H_COMSPEC
 call v_ls_or
 ROW l_comspec
 mov si,H_BLASTER
 call v_ls_or
 ROW l_blaster
; Seite 2, Speicher: konventionell, Erweiterung, XMS, EMS und die
; GEOS-Speicherverwaltung aus der GEOS.INI.
; CMOS-Erweiterung gibt es erst ab dem AT (CPU-Stufe 2); darunter
; steht ein Hinweis statt einer Zahl. INT 15h: FFFFh heisst nicht
; unterstuetzt; null bei vorhandenem XMS heisst, der XMS-Treiber
; hat den Speicher schon uebernommen, und genau das steht dann da.
 ; ================= page 2: memory =================
 mov al,2
 call r_page
 HEAD h_conv
 mov es,[V_LSEG]
 mov ax,[es:H_CONV]
 xor dx,dx
 call v_kb
 ROW l_int12
 HEAD h_ext
 mov es,[V_LSEG]
 mov ax,[es:H_CMOS]
 cmp word [es:H_CPU],2
 jae .cm
 VS v_noat
 jmp .cm2
.cm:
 xor dx,dx
 call v_kb
.cm2:
 ROW l_cmos
 mov es,[V_LSEG]
 mov ax,[es:H_I15]
 cmp ax,0xffff
 jne .i1
 VS v_nosup
 jmp .i3
.i1:
 or ax,ax
 jnz .i2
 cmp word [es:H_XMS],0
 je .i2
 VS v_xmsby
 jmp .i3
.i2:
 xor dx,dx
 call v_kb
.i3:
 ROW l_int15
; XMS-Block: ohne Treiber nur die Nein-Zeile und weiter zu EMS.
; Mit Treiber: Version und Treiberversion als BCD-Zahlen (v_bcd),
; freier Speicher gesamt und groesster freier Block, je in KB.
; Die Spruenge zu .ems halten die beiden Faelle auseinander,
; damit keine Zeile doppelt oder mit altem Wert erscheint.
 HEAD h_xms
 mov es,[V_LSEG]
 cmp word [es:H_XMS],0
 jne .x1
 VS v_no
 ROW l_drv
 jmp .ems
.x1:
 VS v_yes
 VS s_commasp
 VS v_xmsv
 call v_sp
 mov es,[V_LSEG]
 mov ax,[es:H_XMSV]
 call v_bcd
 VS s_commasp
 VS v_xmsdrv
 call v_sp
 mov es,[V_LSEG]
 mov ax,[es:H_XMSR]
 call v_bcd
 ROW l_drv
 mov es,[V_LSEG]
 mov ax,[es:H_XMSF]
 xor dx,dx
 call v_kb
 ROW l_xfree
 mov es,[V_LSEG]
 mov ax,[es:H_XMSL]
 xor dx,dx
 call v_kb
 ROW l_xlarge
; EMS-Block: wie XMS erst Treiber ja/nein, dann die Version aus
; den beiden Halbbytes von H_EMSV (oberes Halbbyte Hauptzahl).
; Freie und gesamte Seiten werden mal 16 in KB umgerechnet,
; weil eine EMS-Seite 16 KB gross ist; das Ergebnis geht als
; 32-Bit-Wert DX:AX in v_kb, weil es 65535 KB uebersteigen kann.
.ems:
 HEAD h_ems
 mov es,[V_LSEG]
 cmp word [es:H_EMS],0
 jne .e1
 VS v_no
 ROW l_drv
 jmp .gm
.e1:
 VS v_yes
 VS s_commasp
 VS v_emsv
 call v_sp
 mov es,[V_LSEG]
 mov ax,[es:H_EMSV]
 push ax
 mov cl,4
 shr ax,cl
 call v_n
 mov al,'.'
 call v_c
 pop ax
 and ax,15
 call v_n
 ROW l_drv
 mov es,[V_LSEG]
 mov ax,[es:H_EMSF]
 mov cx,16
 mul cx
 call v_kb
 call v_sp
 VS v_of
 call v_sp
 mov es,[V_LSEG]
 mov ax,[es:H_EMST]
 mov cx,16
 mul cx
 call v_kb
 ROW l_efree
; GEOS-Speicherverwaltung: Treiber, Handles und Auslagerungsdatei
; direkt aus der GEOS.INI. Die Groesse der Auslagerung steht nur
; da, wenn der Schluessel size vorhanden ist (ini_get meldet das
; ueber das Carry-Flag); die Einheit KB wird angehaengt, weil in
; der INI nur die Zahl steht. Das v_reset danach raeumt den Wert
; fuer die naechste Seite auf, falls die Zeile ausfiel.
.gm:
 HEAD h_gmem
 INIROW l_gmemdrv,s_ssystem,s_kmemory
 INIROW l_handles,s_ssystem,s_khandles
 INIROW l_swap,s_sdiskswap,s_kfile
 mov si,s_sdiskswap
 mov bx,s_ksize
 call ini_get
 jc .nsw
 VS v_kb_s
 ROW l_swsize
.nsw:
 call v_reset
; Seite 3, Bildschirm: GEOS-Treiber aus der INI, Farbmodus, dann
; die Grafikkarte selbst. Der Farbmodus haengt an V_TC: TrueColor-
; Treiber oder der 16-Farben-Modus; die Texte stehen in texts.inc.
; Videomodus als Hexwert, mit drei Stellen, wenn er ueber FFh
; liegt, sonst mit zwei. Aufloesung immer, Farbtiefe nur bei
; erkanntem Wert, damit keine leere Zeile entsteht.
 ; ================= page 3: screen =================
 mov al,3
 call r_page
 HEAD h_gscr
 INIROW l_device,s_sscreen,s_kdevice
 INIROW l_drv,s_sscreen,s_kdriver
 mov si,v_16
 cmp word [V_TC],0
 je .tc
 mov si,v_tc
.tc:
 call v_s
 ROW l_cmode
 HEAD h_card
 mov es,[V_LSEG]
 mov ax,[es:H_VMODEV]
 mov cl,2
 cmp ax,0xff
 jbe .vm
 mov cl,3
.vm:
 call v_hexh
 ROW l_vmode
 call v_resolution
 ROW l_res
 mov es,[V_LSEG]
 cmp word [es:H_BPP],0
 je .nbpp
 call v_depth
 ROW l_depth
.nbpp:
; VESA-BIOS: ohne VBE nur die Nein-Zeile und weiter zum Fenster.
; Mit VBE: Version (Hauptzahl im hoeheren Byte), OEM-Text oder
; Ersatz, Anbieter/Produkt nur bei vorhandenem Anbieternamen und
; Videospeicher: H_VBEMEM zaehlt 64-KB-Bloecke, darum mal 64.
 mov es,[V_LSEG]
 cmp word [es:H_VBE],0
 jne .vb
 VS v_no
 ROW l_vbe
 jmp .win
.vb:
 VS v_vbe
 call v_sp
 mov es,[V_LSEG]
 mov ax,[es:H_VBEV]
 push ax
 mov al,ah
 xor ah,ah
 call v_n
 mov al,'.'
 call v_c
 pop ax
 xor ah,ah
 call v_n
 ROW l_vbe
 mov si,H_VBEOEM
 call v_ls_or
 ROW l_oem
 mov es,[V_LSEG]
 cmp byte [es:H_VBEVEN],0
 je .nv
 mov si,H_VBEVEN
 call v_ls
 VS s_slashsp
 mov si,H_VBEPRD
 call v_ls
 ROW l_vprod
.nv:
 mov es,[V_LSEG]
 mov ax,[es:H_VBEMEM]
 mov cx,64
 mul cx
 call v_kb
 ROW l_vmem
; Programmfenster: Groesse und Ursprung im Dokument. Diese Werte
; kommen aus den Fensterdaten in gwtest.nasm (V_VW/V_VH, V_OX/V_OY)
; und aendern sich beim Vergroessern; weil der Bericht bei jedem
; Zeichnen neu gebaut wird, stimmen sie immer mit der Anzeige.
.win:
 HEAD h_win
 mov ax,[V_VW]
 call v_n
 VS s_times
 mov ax,[V_VH]
 call v_n
 ROW l_size
 mov ax,[V_OX]
 call v_n
 VS s_commasp
 mov ax,[V_OY]
 call v_n
 ROW l_origin
; Seite 4, GEOS: Version aus der INI, Zielprofil als fester Text
; und Groesse der KERNEL.EXE, wenn sie ermittelt wurde (H_KOK).
; Das GEOS-Verzeichnis wird aus Laufwerksbuchstabe und Pfad
; zusammengesetzt; fehlt der fuehrende Schraegstrich im Pfad,
; wird er ergaenzt, damit aus C: und GEOWORKS ein lesbarer
; absoluter Pfad wird statt einer relativen Angabe.
 ; ================= page 4: GEOS =================
 mov al,4
 call r_page
 HEAD h_ver
 call v_geosver
 ROW l_geos
 VS v_proto
 ROW l_proto
 mov es,[V_LSEG]
 cmp word [es:H_KOK],0
 je .nk
 mov ax,[es:H_KSZLO]
 mov dx,[es:H_KSZHI]
 call v_nt
 call v_sp
 VS v_bytes
 ROW l_kernel
.nk:
 mov es,[V_LSEG]
 mov al,[es:H_DRV]
 add al,'A'
 call v_c
 mov al,':'
 call v_c
 mov si,H_GPATH
 cmp byte [es:si],'\'
 je .gp
 mov al,'\'
 call v_c
.gp:
 call v_ls
 ROW l_dir
; Oberflaeche und Geraete: fast alles direkt aus der GEOS.INI,
; darum hier die INIROW-Zeilen. Bei der Systemschrift stehen
; Schrift-ID und -groesse in einer Zeile: erst fontid mit Strich
; als Ersatz, dann fontsize angehaengt; fehlt die Groesse, bleibt
; es bei der ID. Hintergrund, Autostart, Tastatur, Maus, Drucker
; und Task-Treiber sind reine INI-Werte ohne Umrechnung.
 HEAD h_ui
 INIROW l_gui,s_sui,s_kgeneric
 INIROW l_sui,s_sui,s_kspecific
 mov si,s_ssystem
 mov bx,s_kfontid
 call ini_get_or_dash
 call v_sp
 mov si,s_ssystem
 mov bx,s_kfontsize
 call ini_get
 ROW l_font
 INIROW l_backgr,s_sui,s_kbackground
 INIROW l_autost,s_sui,s_kexec
 HEAD h_dev
 INIROW l_kbd,s_skeyboard,s_kdevice
 INIROW l_kdrv,s_skeyboard,s_kdriver
 INIROW l_mouse,s_smouse,s_kdevice
 INIROW l_mdrv,s_smouse,s_kdriver
 INIROW l_printer,s_sprinter,s_kprinters
 INIROW l_nprint,s_sprinter,s_knprint
 INIROW l_task,s_swelcome,s_ktask
; Seite 5, Leistung: Prozessor- und Grafikmesswerte. Ohne Messung
; steht bei der Grafik ein Hinweis und die Messzeilen fallen weg;
; der Sprung zu .pe ueberspringt sie, haengt aber die Klangseite
; noch an. Mit Messung: Rechtecke, Texte, Ellipsen und Bitmaps
; je Sekunde ueber v_ops, dazu Speicherzugriffe je Sekunde.
; Dateimessung (Schreiben/Lesen in KB je Sekunde) nur, wenn sie
; erfolgreich war (B_FOK); sonst fehlen die beiden Zeilen, statt
; Nullwerte als Ergebnis auszugeben.
; sound_rows aus sound.inc haengt die Zeilen der Seite 9 an und
; beendet build_report; darum steht das ret erst danach.
 ; ================= page 5: performance =================
 mov al,5
 call r_page
 HEAD h_pcpu
 mov es,[V_LSEG]
 cmp word [es:H_SPD],0
 je .p1
 mov ax,[es:H_LOOPLO]
 mov dx,[es:H_LOOPHI]
 call v_nt
 ROW l_loops
.p1:
 call v_speed
 ROW l_index
 HEAD h_pgfx
 mov es,[V_LSEG]
 cmp word [es:H_BENCH],0
 jne .p2
 VS v_notyet
 ROW l_status
 jmp .pe
.p2:
 mov ax,[es:B_RECT]
 call v_ops
 ROW l_rect
 mov es,[V_LSEG]
 mov ax,[es:B_TEXT]
 call v_ops
 ROW l_text
 mov es,[V_LSEG]
 mov ax,[es:B_ELL]
 call v_ops
 ROW l_ell
 mov es,[V_LSEG]
 mov ax,[es:B_BMP]
 call v_ops
 ROW l_bmp
 HEAD h_psys
 mov es,[V_LSEG]
 mov ax,[es:B_MEM]
 call v_ops
 ROW l_mem
 mov es,[V_LSEG]
 cmp word [es:B_FOK],0
 je .pe
 mov ax,[es:B_WR]
 xor dx,dx
 call v_nt
 call v_sp
 VS v_kbps
 ROW l_fwr
 mov es,[V_LSEG]
 mov ax,[es:B_RD]
 xor dx,dx
 call v_nt
 call v_sp
 VS v_kbps
 ROW l_frd
.pe:
 call sound_rows
 ret

; mb_names: Klarnamen zu den Modell-Bytes F8h bis FFh in dieser
; Reihenfolge; der Index ist Modell-Byte minus F8h (siehe Seite 1).
mb_names: dw v_mbf8,v_mbf9,v_mbfa,v_mbfb,v_mbfc,v_mbfd,v_mbfe,v_mbff

; v_ports: Schnittstellenliste wie COM1 (3F8h), COM2 (2F8h) bauen.
; BX zeigt auf die Adressen im Zustandsblock, CX ist ihre Anzahl
; und DL der Buchstabe C oder L fuer COM oder LPT. Nulladressen
; werden uebersprungen; SI zaehlt die gefundenen, damit Kommas nur
; zwischen Eintraegen stehen und am Ende keine steht. DH ist die
; laufende Nummer als Zeichen ab 1. Die Adresse erscheint dreistellig
; hexadezimal mit h, wie man sie aus DOS-Zeiten kennt. Wurde gar
; keine Schnittstelle gefunden, steht der Keine-Text da.
; Register: BX wandert durch die Adresstabelle, CX zaehlt die
; Schleife; beide werden vom Aufrufer nicht weiter gebraucht.
; "COM1 (3F8h), COM2 (2F8h)": BX = first address in the state block,
; CX = count, DL = 'C' or 'L'
v_ports:
 mov es,[V_LSEG]
 xor si,si                        ; found
 mov dh,'1'
.p:
 mov ax,[es:bx]
 or ax,ax
 jz .n
 push ax
 or si,si
 jz .f
 push si
 mov si,s_commasp
 call v_s
 pop si
.f:
 inc si
 push si
 mov si,s_com
 cmp dl,'C'
 je .c
 mov si,s_lpt
.c:
 call v_s
 pop si
 mov al,dh
 call v_c
 mov al,' '
 call v_c
 mov al,'('
 call v_c
 pop ax
 push cx
 mov cl,3
 call v_hexh
 pop cx
 mov al,')'
 call v_c
.n:
 add bx,2
 inc dh
 loop .p
 or si,si
 jnz .r
 VS v_none
.r:
 ret

; v_bcd: BCD-Version ausgeben, etwa 0300h als 3.00. BCD heisst:
; Jede Halbbyte-Stelle ist eine Dezimalziffer, darum wird nicht
; gerechnet, sondern die Stellen werden als Ziffern ausgegeben.
; Das hoehere Byte ist die Hauptzahl ohne fuehrende Null, das
; niedrigere die zweistellige Unterzahl mit fuehrender Null.
; v_hexdig gibt ein Byte als zwei BCD-Ziffern aus und laesst die
; Zehnerstelle weg, wenn sie null ist (aus 03 wird 3, aus 30 wird 30).
; AX = BCD version (0x0300 -> 3.00)
v_bcd:
 push ax
 push cx
 mov al,ah
 call v_hexdig
 mov al,'.'
 call v_c
 pop cx
 pop ax
 push cx
 xor ah,ah
 mov cl,2
 call v_hex
 pop cx
 ret
v_hexdig:                         ; AL as two BCD digits, no leading zero above
 push ax
 push cx
 mov ah,al
 mov cl,4
 shr al,cl
 cmp ah,0x10
 jb .one
 add al,'0'
 call v_c
.one:
 mov al,ah
 and al,15
 add al,'0'
 call v_c
 pop cx
 pop ax
 ret

; v_ls_or: Zeichenkette aus dem Zustandsblock anhaengen oder, wenn
; sie leer ist, den Ersatztext nicht gesetzt. Fuer Werte, die in
; der Umgebung oder im VBE-Block fehlen koennen (COMSPEC, BLASTER,
; OEM-Text), damit die Zeile nie einfach leer bleibt.
; state block string or "nicht gesetzt"
v_ls_or:
 mov es,[V_LSEG]
 cmp byte [es:si],0
 je .n
 call v_ls
 ret
.n:
 VS v_noset
 ret

; Feste Trennstuecke fuer zusammengesetzte Werte. s_slash und
; s_slashsp haben denselben Inhalt, aber verschiedene Namen, weil
; sie an verschiedenen Stellen gemeint sind (Familie/Modell/Stufe
; und Anbieter / Produkt); zusammenlegen wuerde die Lesart verwischen.
; Darunter die GEOS.INI-Abschnitte und -Schluessel als Zeichenketten:
; Sie muessen exakt so heissen wie in der Datei, auch mit Leerzeichen
; in screen 0 und task driver. s_kfontdrv wird in dieser Datei
; nicht benutzt; wofuer er vorgesehen war, ist hier nicht belegt.
; Wer hier einen Schluessel aendert, aendert, was der Bericht aus
; der GEOS.INI liest; die Beschriftungen stehen dagegen in texts.inc.
s_commasp: db ', ',0
s_slash: db ' / ',0
s_slashsp: db ' / ',0
s_com: db 'COM',0
s_lpt: db 'LPT',0
; GEOS.INI sections and keys
s_sscreen: db 'screen 0',0
s_ssystem: db 'system',0
s_sui: db 'ui',0
s_skeyboard: db 'keyboard',0
s_smouse: db 'mouse',0
s_sprinter: db 'printer',0
s_swelcome: db 'welcome',0
s_sdiskswap: db 'diskswap',0
s_kdevice: db 'device',0
s_kdriver: db 'driver',0
s_kmemory: db 'memory',0
s_khandles: db 'handles',0
s_kfile: db 'file',0
s_ksize: db 'size',0
s_kgeneric: db 'generic',0
s_kspecific: db 'specific',0
s_kfontid: db 'fontid',0
s_kfontsize: db 'fontsize',0
s_kfontdrv: db 'font',0
s_kbackground: db 'background',0
s_kexec: db 'execonstartup',0
s_kprinters: db 'printers',0
s_knprint: db 'numberofprinters',0
s_ktask: db 'task driver',0
s_kversion: db 'versiontext',0
