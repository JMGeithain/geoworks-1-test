; SPDX-License-Identifier: MIT
; info.inc - "Info ueber GeoWorks 1.x Test", the info window of the
; BeispielApp 2.4 (as under FreeGEOS): a real GenSummons with a GenView of
; fixed size (INFO_W x INFO_H, made by tools/postbuild.pl). The view sends
; MSG_META_EXPOSED (0x0049) to our process; we draw name, version, the JME
; logo and the copyright there, every line centred with the Berkeley widths
; (berkwidth.inc). OK closes (state 0x80), ESC too (OK moniker byte 0xFE).

%define INFO_DLG  0x82      ; chunk of the GenSummons (checked by postbuild.pl)
%define INFO_W    320       ; size of the view (also in postbuild.pl)
%define INFO_H    238
%define V_WTAB    0xD4      ; width table of the current size (DGROUP)
%define C_DLG     7         ; dialog grey (Motif)

; Datei > Info, key I
info_open:
 push ax
 push bx
 push cx
 push dx
 push si
 push di
 push bp
 mov bx,UI_RES
 KCALL 150                        ; GeodeGetResourceHandle -> BX
 mov si,INFO_DLG
 mov ax,0x4197                    ; MSG_GEN_INTERACTION_INITIATE
 xor cx,cx
 xor dx,dx
 xor bp,bp
 xor di,di                        ; send
 KCALL 169                        ; ObjMessage
 pop bp
 pop di
 pop si
 pop dx
 pop cx
 pop bx
 pop ax
 ret

; process method 0x0049 (MSG_META_EXPOSED from the info view), CX = window
info_exposed:
 mov di,cx
 KCALL 211                        ; GrCreateState
 KCALL 446                        ; GrBeginUpdate
 call info_paint
 KCALL 447                        ; GrEndUpdate
 KCALL 212                        ; GrDestroyState
 retf

info_paint:
 mov al,C_DLG
 call set_area
 xor ax,ax
 xor bx,bx
 mov cx,INFO_W+8
 mov dx,INFO_H+8
 call fill
 mov al,C_BLACK
 call set_tcol
 mov ax,14
 call info_font
 mov si,s_iname
 mov bx,6
 call info_center
 mov ax,12
 call info_font
 mov si,s_iver
 mov bx,28
 call info_center
 mov ax,10
 call info_font
 mov si,s_i1
 mov bx,50
 call info_center
 mov si,s_i2
 mov bx,64
 call info_center
 ; JME logo 72 x 72
 mov ax,INFO_W-72
 shr ax,1
 mov bx,86
 push di
 push ds
 push cs
 pop ds
 mov si,logo_bmp
 xor dx,dx                        ; no callback
 xor cx,cx
 KCALL 326                        ; GrDrawBitmap
 pop ds
 pop di
 mov ax,12
 call info_font
 mov si,s_icopy
 mov bx,166
 call info_center
 mov si,s_iauth
 mov bx,184
 call info_center
 mov ax,10
 call info_font
 mov si,s_i3
 mov bx,206
 call info_center
 mov si,s_i4
 mov bx,220
 jmp info_center

; AX = point size (9, 10, 12, 14, 18): Berkeley, plain
info_font:
 mov bx,bw9
 cmp ax,10
 jb .t
 mov bx,bw10
 cmp ax,12
 jb .t
 mov bx,bw12
 cmp ax,14
 jb .t
 mov bx,bw14
 cmp ax,18
 jb .t
 mov bx,bw18
.t:
 mov [V_WTAB],bx
 mov dx,ax
 mov cx,F_BERK
 call set_font
 mov ax,0xff00
 call set_style
 ret

; CS:SI text centred in line BX
info_center:
 push bx
 xor dx,dx
 push si
.w:
 mov al,[cs:si]
 or al,al
 jz .e
 inc si
 sub al,0x20
 jb .w
 xor ah,ah
 mov bx,ax
 add bx,[V_WTAB]
 mov al,[cs:bx]
 add dx,ax
 jmp .w
.e:
 pop si
 pop bx
 mov ax,INFO_W
 sub ax,dx
 sar ax,1
 jns .x
 xor ax,ax
.x:
 jmp text_cs

; GEOS character set: 0x9A o-umlaut, 0x9F u-umlaut, 0xA9 copyright
s_iname: db 'GeoWorks 1.x Test',0
s_iver:  db 'Version 1.2',0
%ifdef LANG_EN
s_i1:    db 'System information and SDK showcase',0
s_i2:    db 'for GeoWorks Ensemble 1.2 (kernel 1.28)',0
%else
s_i1:    db 'Systeminformation und Vorf',0x9F,'hrung des SDK',0
s_i2:    db 'f',0x9F,'r GeoWorks Ensemble 1.2 (Kernel 1.28)',0
%endif
s_icopy: db '2026 ',0xA9,' by M',0x9A,'llerjaner',0
s_iauth: db 'Johannes M',0x9A,'ller, Syhra',0
%ifdef LANG_EN
s_i3:    db '8086 assembler (NASM), SDK pcgeos-1-sdk-v2',0
s_i4:    db 'Licence: MIT',0
%else
s_i3:    db '8086-Assembler (NASM), SDK pcgeos-1-sdk-v2',0
s_i4:    db 'Lizenz: MIT',0
%endif

%include "berkwidth.inc"
%include "logo.inc"
