;---------------------------------------------------------------
;		Internal Editor
;
;	From version 4.05, adapted to the data structures, dialogs
;	and long file names of 4.99.
;
;	The text lies in EdSeg, EdLen bytes of it. The line with the
;	cursor is edited in EditBuf: T50_00 reads it from the text,
;	T51_00 writes it back. A line longer than EditBuf is edited
;	in parts, EdWhole is 0 then.
;
;	Registers, unless told otherwise:
;		   ES - main data
;		DS:SI - position in the text (paragraph normalized)
;		DX BX - offset in the text
;		   DI - line number
;---------------------------------------------------------------

		.CONST
EdEdit_S	DB	"Edit:",0
EdLine_S	DB	"Line",0
EdCol_S		DB	"Col",0
EdFree_S	DB	"Free",0
BigFi1_S	DB	"The file",0
BigFi2_S	DB	"is too large for Edit.",0
BigFi3_S	DB	"View",0FFh,3,"Cancel",0
NewFi_S		DB	"New-file",0FFh,3,"Cancel",0
SavCn1_S	DB	"You've made changes since the last save.",0
SavCn2_S	DB	"Save",0FFh,3,"Don't save",0FFh,3,"Continue editing",0
SavAs_S		DB	"Save this file as",0FFh,LenStr-17,0
SavFi_S		DB	"Saving the file",0
SavEr_S		DB	"There was an error writing the file",0
SavRO_S		DB	"Do you wish to save it anyway?",0
SavEx_S		DB	"Do you wish to write over it?",0
SavRO1_S	DB	"Save",0FFh,3,"Cancel",0
ExtNew1_S	DB	"There is no room for a longer extension file.",0
ExtNew2_S	DB	"It will be used when VC is started again.",0

		.DATA
Edit_T		DW	0009h, T03_00		; Tab
		DW	0011h, T04_00		; ^Q
		DW	4B00h, T05_00		; Left
		DW	0013h, T05_00		; ^S
		DW	4D00h, T06_00		; Right
		DW	0004h, T06_00		; ^D
		DW	7300h, T07_00		; ^Left
		DW	0001h, T07_00		; ^A
		DW	7400h, T08_00		; ^Right
		DW	0006h, T08_00		; ^F
		DW	4800h, T09_00		; Up
		DW	0005h, T09_00		; ^E
		DW	5000h, T10_00		; Down
		DW	0018h, T10_00		; ^X
		DW	4900h, T11_00		; PgUp
		DW	0012h, T11_00		; ^R
		DW	5100h, T12_00		; PgDn
		DW	0003h, T12_00		; ^C
		DW	4700h, T13_00		; Home
		DW	4F00h, T14_00		; End
		DW	8400h, T15_00		; ^PgUp
		DW	7600h, T16_00		; ^PgDn
		DW	7700h, T15_00		; ^Home
		DW	7500h, T16_00		; ^End
		DW	5300h, T20_00		; Del
		DW	0007h, T20_00		; ^G
		DW	0008h, T21_00		; BackSpace
		DW	007Fh, T22_00		; ^BS
		DW	0017h, T22_00		; ^W
		DW	0014h, T23_00		; ^T
		DW	000Bh, T24_00		; ^K
		DW	0019h, T25_00		; ^Y
		DW	0015h, T26_00		; ^U
		DW	3E00h, T30_00		; F4
		DW	4100h, T31_00		; F7
		DW	5A00h, T32_00		; Shift F7
		DW	5500h, T33_00		; Shift F2
		DW	3C00h, T34_00		; F2
		DW	001Bh, T35_00		; Esc
		DW	4400h, T35_00		; F10
		DW	5D00h, T35_01		; Shift F10
		DW	0
EditSearch_T	DW	Edit_S, Search_S, SearchCase_S
EditSearching_T	DW	Edit_S, 0, SrchStr
; All these boxes take their lines from ReadEdit_T
SavFi_P		DB	Box_C, 0, 0, 0
		DW	Inc0_S
		DW	SavFi_S
		DW	Line1_S
		DW	0
SavAs_P		DB	Box_C, BoxCu_C, 0, 0
		DW	Inc0_S
		DW	SavAs_S
		DW	Empty_S
		DW	0
SavAs_B		BOXHD	< SavAs_P, 500h, 0, Dialog_K, Def_M, Default_H, 0 >
		BOXMN	< w_InpStr, 0,0,0,0, 305h, SourceFile, LenStrFull+LenStr >
		DB	0
SavCn_P		DB	Err_C, ErInv_C, ErInv_C, 0
		DW	Inc0_S
		DW	SavCn1_S
		DW	SavCn2_S
		DW	0
SavCn_B		BOXHD	< SavCn_P, 500h, 0, Dialog_K, Def_M, Default_H, 1 >
		BOXMN	< w_Button, 0,0,0,0, 3EDh, SavCn_D, 0 >
		DB	0
BigFi_P		DB	Err_C, ErInv_C, ErInv_C, 0
		DW	Inc0_S
		DW	BigFi1_S
		DW	Line1_S
		DW	BigFi2_S
		DW	BigFi3_S
		DW	0
BigFi_B		BOXHD	< BigFi_P, 900h, 0, Dialog_K, Def_M, Default_H, 0 >
		BOXMN	< w_Button, 0,0,0,0, 5F8h, BigFi_D, 0 >
		DB	0
NewFi_P		DB	Err_C, ErInv_C, ErInv_C, 0
		DW	Inc0_S
		DW	NoFnd_S
		DW	Line1_S
		DW	NewFi_S
		DW	0
NewFi_B		BOXHD	< NewFi_P, 900h, 0, Dialog_K, Def_M, Default_H, 0 >
		BOXMN	< w_Button, 0,0,0,0, 4F6h, NewFi_D, 0 >
		DB	0
SavEr_P		DB	Err_C, ErInv_C, ErInv_C, 0
		DW	Inc0_S
		DW	SavEr_S
		DW	Line1_S
		DW	Ok_S
		DW	0
SavEr_B		BOXHD	< SavEr_P, 900h, 0, Dialog_K, Def_M, Default_H, 2 >
		BOXMN	< w_Button, 0,0,0,0, 4FEh, OkMn_D, 0 >
		DB	0
SavRO_P		DB	Err_C, ErInv_C, ErInv_C, 0
		DW	Inc0_S
		DW	DelReadOnly_S
		DW	Line1_S
		DW	SavRO_S
		DW	SavRO1_S
		DW	0
SavRO_B		BOXHD	< SavRO_P, 900h, 0, Dialog_K, Def_M, Default_H, 1 >
		BOXMN	< w_Button, 0,0,0,0, 5F8h, BigFi_D, 0 >
		DB	0
ExtNew_P	DB	Box_C, BoxCu_C, BoxCu_C, 0
		DW	Inc0_S
		DW	ExtNew1_S
		DW	ExtNew2_S
		DW	Ok_S
		DW	0
ExtNew_B	BOXHD	< ExtNew_P, 500h, 0, Dialog_K, Def_M, EditExt_H, 0 >
		BOXMN	< w_Button, 0,0,0,0, 4FEh, OkMn_D, 0 >
		DB	0
EdHint_P	DB	HlpMn_C, HlpMn_C, HlpMn_C, HlpMn_C
SavEx_P		DB	Err_C, ErInv_C, ErInv_C, 0
		DW	Inc0_S
		DW	CopyOver1_S
		DW	Line1_S
		DW	SavEx_S
		DW	SavRO1_S
		DW	0
SavEx_B		BOXHD	< SavEx_P, 900h, 0, Dialog_K, Def_M, Default_H, 1 >
		BOXMN	< w_Button, 0,0,0,0, 5F8h, BigFi_D, 0 >
		DB	0
SavCn_D		DB	 6, 0
		DB	12, 7
		DB	18,20
		DB	 0
BigFi_D		DB	 6, 0
		DB	 8, 7
		DB	 0
NewFi_D		DB	10, 0
		DB	 8,11
		DB	 0

		.CODE
; Hints below menu and extension files. Not in CONST, which is short of room.
EdHint_S	DB	0B3h,"  !.!  Filename with extension",0
		DB	0B3h,"  !:",0FFh,3,"Drive letter",0
		DB	0B3h,"  !\",0FFh,3,"Path name",0
		DB	0B3h,"  !!",0FFh,3,"!",0
		DB	0B3h,"  !",0FFh,4,"Filename w/o extension",0
		DB	0B3h,"  !@",0FFh,3,"File list",0
EdHint1_S	DB	" User Menu Help ",0
		DB	"File format for user defined menus:",0
		DB	0
		DB	"' comment",0FFh,7,"Comment line",0
		DB	"m: Menu Label",0FFh,3,"Appears in the pop-up menu",0
		DB	0FFh,5,"edit !.!",0FFh,3,"Any DOS command",0
		DB	0FFh,5,"cls",0FFh,8,"Any additional commands",0
EdHint2_S	DB	" Extension File Help ",0
		DB	"Format of the extension file:",0
		DB	0
		DB	"' comment",0FFh,10,"Comment line",0
		DB	"txt: edit !.!",0FFh,6,"Any DOS command",0
		DB	" ",1Eh,0FFh,3,"cls",0FFh,11,"Any additional commands",0
		DB	" ",0C0h,0FFh,80h+16,0C4h," File extension",0

;---------------------------------------------------------------
;	Edit SourceFile
;		   AL - menu (T00_01)
;		BH,BL - begin of the window (T00_02)
;		DH,DL - its size (T00_02)
;		EdArc - 2 for DIRINFO from an archive (T00_02)
;---------------------------------------------------------------
T00_00:		MOV	AL,Fls_M
T00_01:		MOV	BX,100h
		MOV	DL,ES:Columns
		MOV	DH,ES:Lines
		SUB	DH,2
		MOV	ES:EdArc,0
T00_02:		PUSH	ES
		POP	DS
		MOV	DS:EdBase,BX
		MOV	DS:EdSize,DX
		MOV	DS:MouseWin,0
		MOV	DS:MouseCmd,0
		CALL	PutMnu
		CALL	T64_00			; Menu or extension file ?
		MOV	DX,OFFSET ReadEdit_T
		MOV	BX,500h
		MOV	BP,OFFSET ReadFile_P
		CALL	DialBox
		CALL	Window
		XOR	AX,AX
		MOV	DS:EdLen.Lo,AX
		MOV	DS:EdLen.Hi,AX
		MOV	AX,DS:WorkBuffer
		MOV	DS:EdSeg,AX
		MOV	BX,ES
		ADD	BX,DS:SizeDataSeg
		SUB	BX,AX
		MOV	DS:EdSpace,BX
		MOV	DX,OFFSET SourceFile
		MOV	AX,DS:DirInfoNumb
		CMP	DS:ArcPathName,0
		JE	T00_15
		MOV	DS:EdArc,1		; Extracted from an archive
		MOV	AX,DS:TempDirNumb
T00_15:		CMP	DS:EdArc,0
		JE	T00_03
		MOV	DI,OFFSET TmpBuf
		MOV	SI,OFFSET VcTempArc_S
		PUSH	DI
		CALL	MakePathName
		CALL	AddPathSep
		MOV	SI,OFFSET SourceFile
		CALL	CutPath
		CALL	strcpy
		POP	DX
T00_03:		CALL	ChgDisk
		JC	T00_05
		MOV	AL,40h
		CALL	OpenFil
		JNC	T00_06
		CMP	AX,WORD PTR ErrFail
		JE	T00_05
		MOV	DX,OFFSET ReadEdit_T
		MOV	BP,OFFSET FndEr_B
		CMP	AX,WORD PTR 2
		JNE	T00_04
		CMP	DS:EdHelp,0
		JNZ	T00_12
		MOV	BP,OFFSET NewFi_B
		CALL	Dialog
		JNE	T00_05
		JMP	T00_12
T00_04:		CALL	Dialog
T00_05:		CALL	ResWin
		CALL	Window
		CALL	EdDelTemp
		JMP	F34_60			; The title in the Info panel goes
T00_06:		MOV	BX,AX			; Size of the file
		XOR	CX,CX
		XOR	DX,DX
		MOV	AX,4202h
		CALL	Intr21
		JC	T00_10
		MOV	DS:EdLen.Lo,AX
		MOV	DS:EdLen.Hi,DX
		XOR	CX,CX
		XOR	DX,DX
		MOV	AX,4200h
		CALL	Intr21
		JC	T00_10
		MOV	AX,DS:EdLen.Lo		; Is there room for it ?
		MOV	DX,DS:EdLen.Hi
		CMP	DX,10h
		JAE	T00_07
		MOV	CL,4
		SHR	AX,CL
		SHL	DL,CL
		OR	AH,DL
		ADD	AX,WORD PTR 2
		JC	T00_07
		CMP	AX,DS:EdSpace
		JB	T00_08
T00_07:		MOV	AH,3Eh			; File too large
		CALL	Intr21
		MOV	DX,OFFSET ReadEdit_T
		MOV	BP,OFFSET BigFi_B
		CALL	Dialog
		JNE	T00_05
		CALL	ResWin
		CALL	Window
		JMP	F34_70
T00_08:		MOV	SI,DS:EdLen.Lo		; Read file
		MOV	DI,DS:EdLen.Hi
		MOV	DS,DS:EdSeg
T00_09:		MOV	AX,SI
		OR	AX,DI
		JE	T00_11
		MOV	CX,0FF00h
		OR	DI,DI
		JNE	T00_17
		CMP	SI,CX
		JAE	T00_17
		MOV	CX,SI
T00_17:		XOR	DX,DX
		MOV	AH,3Fh
		CALL	Intr21
		JC	T00_10
		CALL	TstBrk
		JC	T00_10
		SUB	SI,AX
		SBB	DI,0
		CMP	AX,CX
		JNE	T00_18
		MOV	AX,DS
		ADD	AX,WORD PTR 0FF0h
		MOV	DS,AX
		JMP	T00_09
T00_18:		SUB	ES:EdLen.Lo,SI		; It became shorter
		SBB	ES:EdLen.Hi,DI
		JMP	T00_11
T00_10:		PUSH	ES
		POP	DS
		MOV	AH,3Eh
		CALL	Intr21
		JMP	T00_05
T00_11:		PUSH	ES
		POP	DS
		MOV	AH,3Eh
		CALL	Intr21
T00_12:		CALL	ResWin
		CALL	Window
		CALL	EdDelTemp		; The text is in memory
		CMP	DS:EdArc,0
		JE	T00_13
		MOV	SI,OFFSET SourceFile	; Save as proposes the bare name
		CALL	CutPath
		MOV	DI,OFFSET TmpBuf
		PUSH	DI
		CALL	strcpy
		POP	SI
		MOV	DI,OFFSET SourceFile
		MOV	CX,LenStrFull+2
		CALL	SaveHistory
T00_13:		MOV	AL,DS:Clock
		MOV	AH,DS:KeyBar
		MOV	DS:EdKeyBar,AX
		MOV	AL,0
		CMP	DS:EdSize.X,79
		JB	T00_14
		MOV	AH,Menu_C		; Status line
		CALL	Color
		MOV	CL,DS:Columns
		MOV	CH,0
		XOR	BX,BX
		PUSH	ES
		CALL	BasAdr
		MOV	AL,' '
		REP	STOSW
		POP	ES
		MOV	DS,CS:SubsSeg
		MOV	SI,OFFSET EdEdit_S
		MOV	BL,1
		CALL	EdPut
		MOV	SI,OFFSET EdLine_S
		MOV	BL,41
		CALL	EdPut
		MOV	SI,OFFSET EdCol_S
		MOV	BL,52
		CALL	EdPut
		MOV	SI,OFFSET EdFree_S
		MOV	BL,70
		CALL	EdPut
		PUSH	ES
		POP	DS
		CALL	T74_00
		MOV	DL,DS:Columns
		MOV	DH,1
		XOR	BX,BX
		CALL	Window
		MOV	AL,1
T00_14:		MOV	DS:EdStat,AL
		CMP	DS:EdHelp,0
		JE	T00_16
		CALL	T76_00
T00_16:
		XOR	AX,AX			; Init vars
		MOV	DS:Quote,AL
		MOV	DS:EdWrite,AL
		MOV	DS:EdHexAs,AL
		MOV	DS:EdHxCur,AL
		MOV	DS:EdTxHex,AL
		MOV	DS:EdChng,AL
		MOV	DS:EdUpDwn,AL
		MOV	DS:EdCurLn,AL
		MOV	DS:EdLine,AX
		MOV	DS:EdCol0,AX
		MOV	DS:EdLin0,AX
		MOV	DS:EdFirst.Lo,AX
		MOV	DS:EdFirst.Hi,AX
		MOV	DS:EdOffst.Lo,AX
		MOV	DS:EdOffst.Hi,AX
		MOV	DS:EdCursr,AX
		MOV	DS:EdUndo,AX
		MOV	DS:EdFndCur.Hi,0FFFFh
		MOV	DS:Clock,AL
		MOV	DS:KeyBar,1
		MOV	DS:EdScrn,1
		MOV	DS:HlpPage,EditKeys_H
		CALL	T50_00
		CALL	AdjustCursorSize
		MOV	DS:EdShape,CX

T00_20:		CALL	T57_02			; Screen
		PUSH	ES
		POP	DS
		MOV	BH,0
		MOV	DS:EdCol,AX
		CMP	DS:EdUpDwn,BH
		JNZ	T00_21
		MOV	DS:EdCol1,AX
		MOV	DL,DS:EdHxCur
		MOV	DS:EdHex1,DL
T00_21:		MOV	DS:EdUpDwn,BH
		MOV	DX,DS:EdLine
		MOV	SI,DS:EdCol0
		MOV	DI,DS:EdLin0
		CMP	DS:EdTxHex,BH
		JNZ	T00_24
		CMP	AX,SI
		JB	T00_22
		JA	T00_23
		OR	SI,SI
		JE	T00_24
T00_22:		MOV	SI,AX
		OR	AX,AX
		JE	T00_24
		DEC	SI
		JMP	T00_24
T00_23:		MOV	BL,DS:EdSize.X
		DEC	BX
		LEA	CX,[BX+SI]
		CMP	AX,CX
		JB	T00_24
		DEC	BX
		MOV	SI,AX
		SUB	SI,BX
T00_24:		CMP	DX,DI
		JAE	T00_25
		MOV	DI,DX
		JMP	T00_26
T00_25:		MOV	BL,DS:EdSize.Y
		LEA	CX,[BX+DI]
		CMP	DX,CX
		JB	T00_26
		DEC	BX
		MOV	DI,DX
		SUB	DI,BX
		JAE	T00_26
		XOR	DI,DI
T00_26:		MOV	CX,DI
		XCHG	SI,DS:EdCol0
		XCHG	DI,DS:EdLin0
		SUB	CX,DI
		JE	T00_33
		PUSH	SI
		PUSH	CX
		PUSHF
		MOV	AX,DS:EdLine
		SUB	AX,DS:EdLin0
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		CALL	T61_00
		XOR	DI,DI
		POPF
		JB	T00_28
		CMP	CX,AX
		JA	T00_29
		CALL	T62_00
T00_27:		CALL	T53_00
		LOOP	T00_27
		JMP	T00_31
T00_28:		XOR	BX,BX
		XOR	DX,DX
		CMP	ES:EdLin0,BX
		JE	T00_32
		NEG	CX
		CMP	CX,AX
		JA	T00_29
		MOV	AX,CX
		CALL	T62_00
T00_29:		MOV	CX,AX
		JCXZ	T00_31
		DEC	DI
T00_30:		CALL	T54_00
		LOOP	T00_30
T00_31:		CALL	T60_00
T00_32:		PUSH	ES
		POP	DS
		MOV	DS:EdFirst.Lo,BX
		MOV	DS:EdFirst.Hi,DX
		POP	CX
		POP	SI
T00_33:		CMP	DS:EdScrn,0
		JNZ	T00_38
		CMP	SI,DS:EdCol0
		JNE	T00_40
		JCXZ	T00_36
		MOV	BX,DS:EdBase
		CMP	CX,1
		JNE	T00_34
		MOV	AH,6
		JMP	T00_35
T00_34:		CMP	CX,-1
		JNE	T00_40
		ADD	BH,DS:EdSize.Y
		DEC	BH
		MOV	AH,7
T00_35:		MOV	AL,0
		CALL	T71_00
		MOV	DS:EdCurLn,0
T00_36:		CMP	DS:EdCurLn,0
		JNZ	T00_37
		CALL	T73_00
T00_37:		JMP	T00_49

T00_38:		MOV	CL,ES:EdSize.Y		; Clear edit window
		MOV	CH,0
		MOV	AL,0
T00_39:		PUSH	CX
		CALL	T70_00
		POP	CX
		INC	AX
		LOOP	T00_39

T00_40:		MOV	CL,DS:EdSize.Y		; Output screen
		MOV	CH,0
		MOV	AL,0
		CALL	T62_00
		MOV	BP,SI
T00_41:		MOV	SI,BP
		CALL	T63_00
		JE	T00_45
		JC	T00_46
		CALL	T53_10
		JNC	T00_43
		MOV	SI,BP
		CALL	T60_00
		CALL	T61_00
		MOV	BP,SI
		CALL	T53_10
		JNC	T00_43
		MOV	SI,BP
		MOV	BP,0FFFFh
		CALL	T72_00
T00_42:		MOV	SI,DS
		ADD	SI,0FF0h
		MOV	DS,SI
		XOR	SI,SI
		CALL	T53_10
		JC	T00_42
		XCHG	BP,SI
		JMP	T00_44
T00_43:		XCHG	BP,SI
		CALL	T72_00
T00_44:		INC	AX
		LOOP	T00_41
		JMP	T00_48
T00_45:		CMP	ES:EdTxHex,0
		JNZ	T00_46
		CALL	T60_00
		SUB	BX,2
		SBB	DX,0
		JB	T00_48
		CALL	T61_00
		PUSH	AX
		CALL	IsCrLfS
		POP	AX
		JMP	T00_47
T00_46:		CMP	ES:EdTxHex,0
		JZ	T00_48
		TEST	SI,0Fh
T00_47:		JNE	T00_48
		XOR	BP,BP
		CALL	T72_00
T00_48:		PUSH	ES
		POP	DS
		CALL	T73_10
		MOV	BX,DS:EdBase
		MOV	DX,DS:EdSize
		CALL	Window
T00_49:		MOV	DS:EdScrn,0
		MOV	DS:EdCurLn,0

		CMP	DS:EdStat,0		; Status line
		JNZ	T00_51
		JMP	T00_60
T00_51:		PUSH	DS			; Is anything new in it ?
		MOV	DS,ES:ScreenBuf
		XOR	SI,SI
		MOV	DI,OFFSET TmpErr
		MOV	CX,80
		REP	MOVSW
		POP	DS
		MOV	AL,' '
		CMP	DS:EdChng,CL
		JZ	T00_52
		MOV	AL,'*'
T00_52:		MOV	AH,' '
		CMP	DS:Quote,CL
		JZ	T00_53
		MOV	AH,'"'
T00_53:		PUSH	ES
		XOR	DI,DI
		MOV	ES,ES:ScreenBuf
		MOV	ES:[DI+2*38],AL
		MOV	ES:[DI+2*39],AH
		POP	ES
		MOV	CX,DS:EdLine
		MOV	BX,46
		CALL	T75_00
		MOV	CX,DS:EdCol
		MOV	BX,56
		CALL	T75_00
		CALL	EdFree
		MOV	CX,BX
		MOV	BX,DX
		MOV	DI,OFFSET TmpBuf
		MOV	AL,3
		CALL	Number
		MOV	SI,OFFSET TmpBuf+6
		MOV	BX,62
		MOV	CX,7
		CALL	EdPutN
		PUSH	DS
		MOV	DS,ES:ScreenBuf
		XOR	SI,SI
		MOV	DI,OFFSET TmpErr
		MOV	CX,80
		REPE	CMPSW
		POP	DS
		JE	T00_60
		XOR	BX,BX
		MOV	DX,150h
		CALL	Window

T00_60:		MOV	CL,0			; Cursor
		MOV	AX,DS:EdCol
		SUB	AX,DS:EdCol0
		CMP	DS:EdTxHex,CL
		JZ	T00_61
		ADD	AL,63
		CMP	DS:EdHexAs,CL
		JNZ	T00_61
		SUB	AL,63
		MOV	DL,AL
		ADD	AL,DL
		ADD	AL,DL
		SHR	DL,1
		SHR	DL,1
		ADD	AL,DL
		ADD	AL,11
		CMP	DS:EdHxCur,CL
		JZ	T00_61
		INC	AX
T00_61:		MOV	BX,DS:EdLine
		SUB	BX,DS:EdLin0
		MOV	AH,BL
		ADD	AX,DS:EdBase
		CALL	gotoxy

T00_70:		CALL	GetMous			; Mouse
		JNZ	T00_71
		MOV	DS:MouseWin,0
		JMP	T00_80
T00_71:		CALL	ClrKbd
		MOV	DS:EdCurLn,1
		MOV	BX,DS:EdBase
		MOV	DX,DS:EdSize
		CMP	DS:MouseWin,0
		JZ	T00_73
		CMP	CH,BH
		JAE	T00_72
		JMP	T09_00
T00_72:		PUSH	BX
		ADD	BH,DH
		CMP	CH,BH
		POP	BX
		JB	T00_73
		JMP	T10_00
T00_73:		CALL	InWind
		JC	T00_70
		MOV	DS:MouseWin,1
		MOV	DS:EdHex1,0
		SUB	CX,BX
		MOV	AL,CL
		MOV	AH,0
		CMP	DS:EdTxHex,0
		JNZ	T00_74
		ADD	AX,DS:EdCol0
		MOV	BX,DS:EdLine
		SUB	BX,DS:EdLin0
		CMP	CH,BL
		JNE	T00_77
		DEC	DX
		CMP	CL,DL
		JB	T00_77
		MOV	CX,100h
		JMP	T06_10
T00_74:		CMP	AL,63
		JAE	T00_76
		MOV	DS:EdHexAs,0
		SUB	AL,11
		JB	T00_75
		MOV	BL,13
		DIV	BL
		SHL	AL,1
		SHL	AL,1
		PUSH	AX
		MOV	AL,AH
		CMP	AL,12
		CMC
		SBB	AL,0
		CBW
		MOV	BL,3
		DIV	BL
		POP	BX
		MOV	DS:EdHex1,AH
		OR	AL,BL
		CBW
		JMP	T00_77
T00_75:		XOR	AX,AX
		JMP	T00_77
T00_76:		MOV	DS:EdHexAs,1
		SUB	AL,63
		CMP	AL,16
		JB	T00_77
		MOV	AL,15
T00_77:		MOV	DS:EdCol1,AX
		MOV	CL,CH
		MOV	CH,0
		MOV	AX,DS:EdLine
		SUB	AX,DS:EdLin0
		SUB	CX,AX
		MOV	AL,1
		JAE	T00_78
		NEG	CX
		MOV	AL,0
T00_78:		JMP	T10_02

T00_80:		MOV	CL,0			; Input
		MOV	AL,Edit_K
		CMP	DS:EdStat,CL
		JZ	T00_81
		INC	AX
		CMP	DS:EdTxHex,CL
		JZ	T00_81
		INC	AX
T00_81:		CALL	Input
		CMP	AL,CL			; Never lose typed characters
		JNE	T00_82
		CALL	ClrKbd
T00_82:		CALL	HidCur
		CMP	AH,0FCh
		JE	T01_02
		CMP	DS:Quote,CL
		JZ	T00_83
		MOV	DS:Quote,CL
		CMP	AL,0
		JE	T01_02
		CMP	DS:EdTxHex,CL
		JZ	T01_03
		JMP	T01_10
T00_83:		MOV	SI,OFFSET Edit_T
		CALL	Case

T01_00:		CMP	AL,0			; Edit
		JE	T01_02
		CMP	DS:EdTxHex,CL
		JNZ	T01_10
		CMP	AL,0Dh			; ASCII Edit
		JNE	T01_01
		JMP	T02_00
T01_01:		OR	AH,AH
		JE	T01_03
		CMP	AL,' '
		JAE	T01_03
T01_02:		JMP	T00_20
T01_03:		CMP	DS:EdSizLn,LenEdit
		JB	T01_04
		CALL	T51_00
		CALL	T50_00
T01_04:		MOV	CX,1
		CALL	EdRoom
		JC	T01_02
		INC	DS:EdSizLn
		MOV	BX,DS:EdCursr
		ADD	BX,OFFSET EditBuf
		MOV	SI,OFFSET EditBuf[LenEdit-2]
		MOV	DI,OFFSET EditBuf[LenEdit-1]
		MOV	CX,SI
		SUB	CX,BX
		INC	CX
		JCXZ	T01_05
		STD
		REP	MOVSB
		CLD
T01_05:		MOV	DS:[BX],AL
		MOV	DS:EdUpdat,1
		JMP	T01_20
T01_10:		MOV	BX,DS:EdOffst.Lo	; Hex Edit
		MOV	DX,DS:EdOffst.Hi
		ADD	BX,DS:EdCursr
		ADC	DX,0
		CALL	T61_00
		CMP	ES:EdHexAs,CL
		JNZ	T01_12
		CALL	TstHex
		JC	T01_02
		MOV	AH,0Fh
		CMP	ES:EdHxCur,CL
		JNZ	T01_11
		MOV	CL,4
		SHL	AX,CL
T01_11:		NOT	AH
		AND	AH,DS:[SI]
		OR	AL,AH
T01_12:		MOV	DS:[SI],AL
		CALL	T63_01
		JNC	T01_15
		CMP	ES:EdHexAs,0
		JNZ	T01_13
		AND	BYTE PTR DS:[SI],0F0h
T01_13:		MOV	AX,DS
		PUSH	ES
		POP	DS
		CMP	SI,0Fh
		JB	T01_14
		SUB	AX,DS:EdSeg
		INC	AX
		CMP	AX,DS:EdSpace
		JB	T01_14
		CALL	Beep
		JMP	T01_15
T01_14:		ADD	DS:EdLen.Lo,1
		ADC	DS:EdLen.Hi,0
		TEST	DS:EdLen.Lo,0Fh
		JNE	T01_15
		MOV	AX,DS:EdLine
		SUB	AX,DS:EdLin0
		INC	AX
		CMP	AL,DS:EdSize.Y
		JAE	T01_15
		INC	DS:EdLine
		ADD	DS:EdOffst.Lo,10h
		CALL	T73_00
		SUB	DS:EdOffst.Lo,10h
		DEC	DS:EdLine
T01_15:		CALL	T73_00
T01_20:		PUSH	ES
		POP	DS
		MOV	DS:EdChng,1
		JMP	T06_00

T02_00:		CMP	DS:EdSizLn,LenEdit-1	; Enter
		JB	T02_01
		CALL	T51_00
		CALL	T50_00
T02_01:		MOV	CX,2
		CALL	EdRoom
		JC	T01_02
		ADD	DS:EdSizLn,2
		MOV	BX,DS:EdCursr
		ADD	BX,OFFSET EditBuf
		MOV	SI,OFFSET EditBuf[LenEdit-3]
		MOV	DI,OFFSET EditBuf[LenEdit-1]
		MOV	CX,SI
		SUB	CX,BX
		INC	CX
		JCXZ	T02_02
		STD
		REP	MOVSB
		CLD
T02_02:		MOV	WORD PTR DS:[BX],0A0Dh
		MOV	DS:EdUpdat,1
		CALL	T51_00
T02_03:		CALL	T50_00
		CALL	T73_00
		MOV	AX,DS:EdLine
		SUB	AX,DS:EdLin0
		INC	AX
		INC	AX
		CMP	AL,DS:EdSize.Y
		JAE	T02_04
		DEC	AX
		MOV	BX,DS:EdBase
		ADD	BH,DS:EdSize.Y
		DEC	BH
		MOV	AH,7
		CALL	T71_00
T02_04:		JMP	T06_14

T03_00:		CMP	DS:EdTxHex,0		; Tab
		JZ	T03_10
		MOV	BX,OFFSET EdHexAs
		CALL	InvVar
		JMP	T00_20
T03_10:		JMP	T01_03

T04_00:		MOV	DS:Quote,1		; Quote
		JMP	T00_20

T05_00:		XOR	CX,CX			; Left
		CMP	DS:EdTxHex,CL
		JZ	T05_10
		CMP	DS:EdHexAs,CL
		JNZ	T05_01
		CMP	DS:EdHxCur,CL
		JZ	T05_01
		MOV	DS:EdHxCur,CL
		JMP	T00_20
T05_01:		MOV	AL,0
		CMP	DS:EdHexAs,CL
		JNZ	T05_02
		MOV	AL,1
T05_02:		CMP	DS:EdCursr,CX
		JE	T05_05
		MOV	DS:EdHxCur,AL
T05_03:		DEC	DS:EdCursr
T05_04:		JMP	T00_20
T05_05:		MOV	AX,DS:EdOffst.Lo
		OR	AX,DS:EdOffst.Hi
		JE	T05_04
		MOV	DS:EdHxCur,1
		JMP	T05_11
T05_10:		CMP	DS:EdCursr,CX
		JNE	T05_03
T05_11:		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		MOV	DI,DS:EdLine
		CALL	T61_00
		CALL	T54_00
		JC	T05_04
		CALL	T51_00
		CALL	T60_00
		PUSH	ES
		POP	DS
		MOV	DS:EdLine,DI
		MOV	DS:EdOffst.Lo,BX
		MOV	DS:EdOffst.Hi,DX
		JMP	T14_11

T06_00:		XOR	CX,CX			; Right
		CMP	DS:EdTxHex,CL
		JZ	T06_10
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		MOV	DI,DS:EdCursr
		ADD	BX,DI
		ADC	DX,CX
		CALL	T63_01
		JC	T06_02
		CMP	DS:EdHexAs,CL
		JNZ	T06_01
		CMP	DS:EdHxCur,CL
		JNZ	T06_01
		INC	DS:EdHxCur
		JMP	T00_20
T06_01:		MOV	DS:EdHxCur,CL
		INC	DI
		CMP	DI,10h
		JAE	T06_14
		MOV	DS:EdCursr,DI
T06_02:		JMP	T00_20
T06_10:		MOV	AX,DS:EdCursr
		CMP	AX,DS:EdSizLn
		JB	T06_11
		CMP	DS:EdWhole,CL
		JNZ	T06_13
		CALL	T51_00
		CALL	T50_00
T06_11:		CALL	T57_02
		CMP	AX,LenEdit-100-1
		JAE	T06_12
		INC	DS:EdCursr
T06_12:		JMP	T00_20
T06_13:		OR	CH,CH
		JNZ	T06_12
T06_14:		CALL	T51_00
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		MOV	DI,DS:EdLine
		CALL	T61_00
		CALL	T53_00
		JC	T06_15
		CALL	T60_00
		PUSH	ES
		POP	DS
		MOV	DS:EdLine,DI
		MOV	DS:EdOffst.Lo,BX
		MOV	DS:EdOffst.Hi,DX
		MOV	DS:EdCursr,0
T06_15:		CALL	T50_00
		JMP	T00_20

T07_00:		CMP	DS:EdTxHex,0		; ^Left
		JNZ	T08_03
		MOV	DI,OFFSET EditBuf
		MOV	DX,DS:EdCursr
		CALL	EdPrevWord
		JMP	T08_02

T08_00:		CMP	DS:EdTxHex,0		; ^Right
		JNZ	T08_03
		MOV	DI,OFFSET EditBuf
		MOV	DX,DS:EdCursr
		CALL	T55_00
		MOV	DS:EdCursr,DX
T08_01:		CALL	T57_00
		MOV	DX,DS:EdSizLn
		SUB	DX,CX
		CMP	DX,DS:EdCursr
		JAE	T08_03
T08_02:		MOV	DS:EdCursr,DX
T08_03:		JMP	T00_20

T09_00:		MOV	AL,0			; Up
		JMP	T10_01

T10_00:		MOV	AL,1			; Down
T10_01:		MOV	CX,1
T10_02:		CALL	T51_00
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		MOV	DI,DS:EdLine
		CALL	T61_00
		JCXZ	T10_06
T10_03:		CMP	AL,0
		JNZ	T10_04
		CALL	T54_00
		JMP	T10_05
T10_04:		CALL	T53_00
T10_05:		JC	T10_06
		LOOP	T10_03
T10_06:		CALL	T60_00
		PUSH	ES
		POP	DS
		MOV	DS:EdLine,DI
		MOV	DS:EdOffst.Lo,BX
		MOV	DS:EdOffst.Hi,DX
		MOV	DS:EdUpDwn,1
		MOV	DX,DS:EdCol1
		XOR	CX,CX
		CMP	DS:EdTxHex,CL
		JNZ	T10_10
		INC	DX
		JMP	T14_12
T10_10:		MOV	DS:EdCursr,DX
		MOV	AL,DS:EdHex1
		MOV	DS:EdHxCur,AL
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		CALL	T61_00
		CALL	T53_10
		PUSH	ES
		POP	DS
		JC	T10_11
		TEST	SI,0Fh
		JZ	T10_12
T10_11:		AND	SI,0Fh
		CMP	SI,DS:EdCursr
		JA	T10_12
		MOV	DS:EdCursr,SI
		MOV	DS:EdHxCur,CL
T10_12:		JMP	T00_20

T11_00:		MOV	AL,0			; PgUp
		JMP	T12_01

T12_00:		MOV	AL,1			; PgDn
T12_01:		CALL	T51_00
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		MOV	DI,DS:EdLine
		MOV	CL,DS:EdSize.Y
		MOV	CH,0
		DEC	CX
		CALL	T61_00
		MOV	BX,ES:EdLine
		SUB	BX,ES:EdLin0
		CMP	AL,0
		JNZ	T12_02
		OR	BX,BX
		JE	T12_03
		MOV	CX,BX
		JMP	T12_03
T12_02:		CMP	CX,BX
		JBE	T12_03
		SUB	CX,BX
T12_03:		CMP	AL,0
		JNZ	T12_04
		CALL	T54_00
		JMP	T12_05
T12_04:		CALL	T53_00
T12_05:		JC	T12_06
		LOOP	T12_03
T12_06:		XOR	CX,CX
		CMP	DI,ES:EdLine
		JE	T12_07
		CALL	T60_00
		PUSH	ES
		POP	DS
		MOV	DS:EdLine,DI
		MOV	DS:EdOffst.Lo,BX
		MOV	DS:EdOffst.Hi,DX
		MOV	DS:EdCursr,CX
		MOV	DS:EdHxCur,CL
T12_07:		CALL	T50_00
		JMP	T00_20

T13_00:		MOV	DS:EdCursr,0		; Home
		MOV	DS:EdHxCur,0
		JMP	T00_20

T14_00:		XOR	CX,CX			; End
		CMP	DS:EdTxHex,CL
		JZ	T14_10
		MOV	DS:EdHxCur,CL
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		CALL	T61_00
		CALL	T53_10
		JC	T14_01
		AND	SI,0Fh
		JNZ	T14_01
		MOV	SI,0Fh
		INC	ES:EdHxCur
T14_01:		MOV	ES:EdCursr,SI
T14_02:		JMP	T00_20
T14_10:		CALL	T57_00
		JAE	T14_13
		CMP	DS:EdWhole,0
		JNZ	T14_13
		CALL	T51_00
T14_11:		CMP	DS:EdTxHex,0
		JNZ	T14_00
		MOV	DX,LenEdit-100
T14_12:		CALL	T50_00
		CALL	T57_01
T14_13:		MOV	AX,DS:EdSizLn
		SUB	AX,CX
		MOV	DS:EdCursr,AX
		JMP	T00_20

T15_00:		XOR	CX,CX			; ^Home, ^PgUp
		CALL	T51_00
		MOV	DS:EdOffst.Lo,CX
		MOV	DS:EdOffst.Hi,CX
		CALL	T50_00
		MOV	DS:EdCursr,CX
		MOV	DS:EdLine,CX
		MOV	DS:EdHxCur,CL
		JMP	T00_20

T16_00:		CMP	DS:EdTxHex,0		; ^End, ^PgDn
		JNZ	T16_10
		CALL	T51_00
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		MOV	DI,DS:EdLine
		CALL	T61_00
T16_01:		CALL	T53_00
		JNC	T16_01
		CALL	T60_00
		JMP	T16_11
T16_10:		MOV	BX,DS:EdLen.Lo
		MOV	DX,DS:EdLen.Hi
		CALL	T61_00
		MOV	DI,DS
		SUB	DI,ES:EdSeg
		AND	BX,0FFF0h
T16_11:		PUSH	ES
		POP	DS
		MOV	DS:EdLine,DI
		MOV	DS:EdOffst.Lo,BX
		MOV	DS:EdOffst.Hi,DX
		JMP	T14_11

T20_00:		CMP	DS:EdTxHex,0		; Del
		JNZ	T20_04
		MOV	AL,1
		MOV	BX,DS:EdCursr
		CMP	BX,DS:EdSizLn
		JAE	T20_05
T20_01:		LEA	DI,[BX+OFFSET EditBuf]
		LEA	SI,[DI+1]
T20_02:		PUSH	SI
		PUSH	DI
		MOV	CX,SI
		SUB	CX,DI
		MOV	DS:EdUndo,CX
		MOV	AX,CX
		MOV	SI,DI
		MOV	DI,OFFSET UndoBuf
		REP	MOVSB
		POP	DI
		POP	SI
		MOV	CX,DS:EdSizLn
		ADD	CX,OFFSET EditBuf
		SUB	CX,SI
		JBE	T20_03
		REP	MOVSB
T20_03:		SUB	DS:EdSizLn,AX
		MOV	DS:EdUpdat,1
		MOV	DS:EdChng,1
T20_04:		JMP	T00_20
T20_05:		CALL	T51_00			; Join with the next line
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		CALL	T61_00
		CALL	T53_00
		JC	T20_04
		CALL	T60_00
		PUSH	ES
		POP	DS
		MOV	DS:EdUndo,2
		MOV	WORD PTR DS:UndoBuf[0],0A0Dh
		PUSH	DS:EdOffst.Hi
		PUSH	DS:EdOffst.Lo
		MOV	DS:EdEndBf.Lo,BX	; Only the line end goes: the line
		MOV	DS:EdEndBf.Hi,DX	; may be longer than the buffer
		SUB	BX,2
		SBB	DX,0
		MOV	DS:EdOffst.Lo,BX
		MOV	DS:EdOffst.Hi,DX
		MOV	DS:EdSizLn,0
		MOV	DS:EdUpdat,1
		CALL	T51_00
		POP	DS:EdOffst.Lo
		POP	DS:EdOffst.Hi
		JMP	T20_11
T20_06:		MOV	DS:EdEndBf.Lo,BX
		MOV	DS:EdEndBf.Hi,DX
		MOV	DS:EdUpdat,1
		CALL	T51_00
T20_11:		CALL	T50_00
		OR	AX,AX
		JZ	T20_10
		CALL	T73_00
		MOV	AX,DS:EdLine
		PUSH	AX
		SUB	AX,DS:EdLin0
		PUSH	AX
		INC	AX
		CMP	AL,DS:EdSize.Y
		JAE	T20_07
		MOV	BX,DS:EdBase
		ADD	BH,AL
		MOV	AH,6
		CALL	T71_00
T20_07:		MOV	CL,DS:EdSize.Y
		MOV	CH,0
		DEC	CX
		POP	AX
		POP	DI
		SUB	CX,AX
		JBE	T20_10
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		CALL	T61_00
		MOV	BX,ES:EdLen.Lo
		MOV	DX,ES:EdLen.Hi
T20_08:		CALL	T53_00
		JC	T20_09
		LOOP	T20_08
		CALL	T60_00
T20_09:		PUSH	ES
		POP	DS
		ADD	DI,CX
		XCHG	BX,DS:EdOffst.Lo
		XCHG	DX,DS:EdOffst.Hi
		XCHG	DI,DS:EdLine
		CALL	T50_00
		CALL	T73_00
		XCHG	BX,DS:EdOffst.Lo
		XCHG	DX,DS:EdOffst.Hi
		XCHG	DI,DS:EdLine
		CALL	T50_00
T20_10:		JMP	T00_20

T21_00:		XOR	CX,CX			; BackSpace
		CMP	DS:EdTxHex,CL
		JZ	T21_10
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		ADD	BX,DS:EdCursr
		ADC	DX,CX
		MOV	AX,BX
		OR	AX,DX
		JE	T20_10
		CALL	T63_01
		JNC	T21_02
		MOV	AX,1
		MOV	DS:EdChng,AL
		SUB	DS:EdLen.Lo,AX
		SBB	DS:EdLen.Hi,CX
		TEST	BL,0Fh
		JNE	T21_01
		MOV	AX,DS:EdLine
		SUB	AX,DS:EdLin0
		CALL	T70_00
		MOV	DL,DS:EdSize.X
		MOV	DH,1
		CALL	Window
T21_01:		MOV	AL,0
		JMP	T05_02
T21_02:		JMP	T05_00
T21_10:		MOV	BX,DS:EdCursr
		OR	BX,BX
		JE	T21_11
		DEC	BX
		MOV	DS:EdCursr,BX
		JMP	T20_01
T21_11:		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		MOV	DI,DS:EdLine
		CALL	T61_00
		CALL	T54_00
		JC	T21_13
		CALL	T51_00
		CALL	T60_00
		PUSH	ES
		POP	DS
		MOV	DS:EdOffst.Lo,BX
		MOV	DS:EdOffst.Hi,DX
		MOV	DS:EdLine,DI
		CALL	T50_00
		CALL	T57_00
		MOV	AX,DS:EdSizLn
		SUB	AX,CX
		MOV	DS:EdCursr,AX
		MOV	AX,DS:EdLine
		MOV	BX,AX
		INC	AX
		SUB	AX,DS:EdLin0
		JNE	T21_12
		MOV	DS:EdLin0,BX
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		MOV	DS:EdFirst.Lo,BX
		MOV	DS:EdFirst.Hi,DX
T21_12:		JMP	T20_05
T21_13:		JMP	T00_20

T22_00:		CMP	DS:EdTxHex,0		; ^BS
		JNZ	T21_13
		MOV	DI,OFFSET EditBuf
		MOV	DX,DS:EdCursr
		CALL	EdPrevWord
		JE	T21_13
		MOV	DS:EdCursr,DX
		JMP	T20_02

T23_00:		CMP	DS:EdTxHex,0		; ^T
		JNZ	T21_13
		MOV	DI,OFFSET EditBuf
		MOV	DX,DS:EdCursr
		CALL	T55_00
		JE	T21_13
		JMP	T20_02

T24_00:		CMP	DS:EdTxHex,0		; ^K
		JNZ	T24_03
		CMP	DS:EdWhole,0
		JNZ	T24_02
		CALL	T51_00			; Of a longer line, only the part
		CALL	T50_00			; that fits into UndoBuf goes
T24_02:		MOV	SI,DS:EdSizLn
		MOV	DI,DS:EdCursr
		CMP	DI,SI
		JAE	T24_03
		ADD	SI,OFFSET EditBuf
		ADD	DI,OFFSET EditBuf
		JMP	T20_02
T24_03:		JMP	T00_20

T25_00:		CMP	DS:EdTxHex,0		; ^Y
		JNZ	T24_03
		CMP	DS:EdWhole,0
		JNZ	T25_01
		CALL	T51_00
		CALL	T50_00
		CMP	DS:EdWhole,0
		JNZ	T25_01
		MOV	DS:EdCursr,0		; As ^K
		JMP	T24_02
T25_01:		MOV	SI,OFFSET EditBuf
		MOV	DI,OFFSET UndoBuf
		MOV	CX,DS:EdSizLn
		PUSH	CX
		REP	MOVSB
		POP	SI
		LEA	AX,[SI+2]
		MOV	DS:EdUndo,AX
		MOV	WORD PTR DS:[SI+OFFSET UndoBuf],0A0Dh
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		CALL	T61_00
		CALL	T53_00
		MOV	BX,ES:EdLen.Lo
		MOV	DX,ES:EdLen.Hi
		JC	T25_02
		CALL	T60_00
T25_02:		PUSH	ES
		POP	DS
		MOV	ES:EdSizLn,0
		MOV	ES:EdCursr,0
		MOV	AL,1
		JMP	T20_06

T26_00:		CMP	DS:EdTxHex,0		; ^U
		JNZ	T26_03
		MOV	CX,DS:EdUndo
		JCXZ	T26_03
		CALL	EdRoom
		JC	T26_03
		CMP	CX,2
		JB	T26_01
		MOV	BX,CX
		MOV	AX,WORD PTR DS:[BX+OFFSET UndoBuf-2]
		CALL	IsCrLf
		JE	T26_04
T26_01:		MOV	AX,LenEdit+1
		SUB	AX,CX
		CMP	DS:EdSizLn,AX
		MOV	AL,0
		JAE	T26_04
		ADD	DS:EdSizLn,CX
		MOV	SI,OFFSET EditBuf[LenEdit-1]
		MOV	DI,SI
		SUB	SI,CX
		PUSH	CX
		MOV	BX,DS:EdCursr
		ADD	BX,OFFSET EditBuf-1
		MOV	CX,SI
		SUB	CX,BX
		JBE	T26_02
		STD
		REP	MOVSB
		CLD
T26_02:		POP	CX
		ADD	DS:EdCursr,CX
		LEA	DI,[SI+1]
		MOV	SI,OFFSET UndoBuf
		REP	MOVSB
		MOV	DS:EdUpdat,1
		MOV	DS:EdChng,1
		JMP	T08_01
T26_03:		JMP	T00_20
T26_04:		CALL	T51_00
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		PUSH	DX
		PUSH	BX
		ADD	BX,DS:EdCursr
		ADC	DX,0
		MOV	DS:EdOffst.Lo,BX
		MOV	DS:EdOffst.Hi,DX
		MOV	DS:EdEndBf.Lo,BX
		MOV	DS:EdEndBf.Hi,DX
		MOV	SI,OFFSET UndoBuf
		MOV	DI,OFFSET EditBuf
		MOV	DS:EdSizLn,CX
		PUSH	CX
		REP	MOVSB
		POP	CX
		MOV	DS:EdUpdat,1
		CALL	T51_00
		POP	BX
		POP	DX
		MOV	DS:EdOffst.Lo,BX
		MOV	DS:EdOffst.Hi,DX
		CMP	AL,0
		JZ	T26_05
		JMP	T02_03
T26_05:		CALL	T50_00
		ADD	DS:EdCursr,CX
		JMP	T08_01

T30_00:		CMP	DS:EdSize.X,80		; F4 - ASCII / Hex
		JB	T30_12
		CALL	T51_00
		XOR	DX,DX
		MOV	DS:EdCol0,DX
		MOV	DS:EdScrn,1
		MOV	BX,OFFSET EdTxHex
		CALL	InvVar
		JZ	T30_10
		MOV	DS:EdHxCur,DL		; ASCII to Hex
		MOV	BX,DS:EdCursr
		ADD	BX,DS:EdOffst.Lo
		ADC	DX,DS:EdOffst.Hi
		CALL	T61_00
		MOV	ES:EdCursr,SI
		XOR	SI,SI
		CALL	T60_00
		MOV	AX,DS
		PUSH	ES
		POP	DS
		SUB	AX,DS:EdSeg
		MOV	DS:EdLine,AX
		MOV	DS:EdLin0,AX
		MOV	DS:EdOffst.Lo,BX
		MOV	DS:EdOffst.Hi,DX
		JMP	T30_11
T30_10:		MOV	AX,DS:EdOffst.Lo	; Hex to ASCII
		MOV	CX,DS:EdOffst.Hi
		ADD	AX,DS:EdCursr
		ADC	CX,DX
		XOR	BX,BX
		XOR	DI,DI
		CALL	T56_00
		MOV	AX,DS:EdLine
		MOV	DS:EdLin0,AX
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
T30_11:		MOV	DS:EdFirst.Lo,BX
		MOV	DS:EdFirst.Hi,DX
T30_12:		JMP	T00_20

T31_00:		MOV	DS:VwSrchSymb,0		; F7 - search
		MOV	DX,OFFSET EditSearch_T
		MOV	BP,OFFSET Search_B
		CALL	Dialog
		JNE	T30_12

T32_00:		CMP	DS:SrchStr,0		; Shift F7 - continue search
		JE	T30_12
		CALL	T51_00
		MOV	DX,OFFSET EditSearching_T
		MOV	BX,500h
		MOV	BP,OFFSET SearchFor_P
		CALL	DialBox
		CALL	Window
		MOV	DS:EdTrans,OFFSET TransNone
		MOV	AL,DS:EdTxHex
		MOV	SI,OFFSET EdTrans - Translate
		CALL	PrepareSearch
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		ADD	BX,DS:EdCursr
		ADC	DX,0
		CMP	BX,DS:EdFndCur.Lo	; The cursor may not have reached the
		JNE	T32_01			; text that was found in a long line
		CMP	DX,DS:EdFndCur.Hi
		JNE	T32_01
		MOV	BX,DS:EdFound.Lo
		MOV	DX,DS:EdFound.Hi
T32_01:		CALL	TstBrk
		JC	T32_07
		MOV	AX,ES:EdLen.Lo
		MOV	CX,ES:EdLen.Hi
		SUB	AX,BX
		SBB	CX,DX
		MOV	CX,8000h
		JB	T32_03
		JA	T32_02
		CMP	AX,CX
		JAE	T32_02
		MOV	CX,AX
T32_02:		JCXZ	T32_03
		CALL	T61_00
		CALL	SearchNext
		JNC	T32_05
		OR	SI,SI
		JE	T32_03
		ADD	BX,SI
		ADC	DX,0
		JMP	T32_01
T32_03:		PUSH	ES
		POP	DS
		MOV	DX,OFFSET EditSearching_T
		MOV	BP,OFFSET SearchError_B
		CALL	Dialog
		JMP	T32_07
T32_05:		PUSH	ES			; Cursor behind the found text
		POP	DS
		MOV	CX,DS:Search.SrLenText
		CMP	AL,0
		JZ	T32_08
		MOV	CX,DS:Search.SrLenHex
T32_08:		ADD	BX,SI
		ADC	DX,0
		ADD	BX,CX
		ADC	DX,0
		CMP	DS:EdTxHex,0
		JZ	T32_06
		XOR	AL,1
		MOV	DS:EdHexAs,AL
		MOV	DS:EdHxCur,0
		MOV	AX,BX
		AND	AX,0FFF0h
		MOV	DS:EdOffst.Lo,AX
		MOV	DS:EdOffst.Hi,DX
		CALL	T61_00
		MOV	AX,DS
		PUSH	ES
		POP	DS
		SUB	AX,DS:EdSeg
		MOV	DS:EdLine,AX
		AND	BX,0Fh
		MOV	DS:EdCursr,BX
		JMP	T32_07
T32_06:		MOV	DS:EdFound.Lo,BX
		MOV	DS:EdFound.Hi,DX
		MOV	AX,BX
		MOV	CX,DX
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		MOV	DI,DS:EdLine
		CALL	T56_00
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		ADD	BX,DS:EdCursr
		ADC	DX,0
		MOV	DS:EdFndCur.Lo,BX
		MOV	DS:EdFndCur.Hi,DX
T32_07:		PUSH	ES
		POP	DS
		CALL	T50_00
		CALL	ResWin
		CALL	Window
		JMP	T00_20

T33_00:		MOV	DS:EdQuit,0		; Shift F2 - save...
T33_01:		MOV	SI,OFFSET SourceFile
		MOV	DI,OFFSET LineBuf2
		CALL	strcpy
		MOV	DX,OFFSET ReadEdit_T
		MOV	BP,OFFSET SavAs_B
		CALL	Dialog
		JNE	T34_02
		CMP	DS:SourceFile,0
		JE	T33_02
		MOV	DX,OFFSET SourceFile	; Ask before writing over a file
		CALL	ChgDisk
		JC	T33_02
		MOV	AX,4300h
		CALL	Intr21
		JC	T34_03
		TEST	CL,fa_RO OR fa_DIR	; They are refused or asked for later
		JNZ	T34_03
		MOV	DX,OFFSET ReadEdit_T
		MOV	BP,OFFSET SavEx_B
		CALL	Dialog
		JE	T34_03
T33_02:		MOV	SI,OFFSET LineBuf2	; The file keeps its name
		MOV	DI,OFFSET SourceFile
		MOV	CX,LenStrFull+2
		CALL	SaveHistory
		JMP	T34_02

T34_00:		CMP	DS:EdArc,0		; F2 - save
		JNZ	T33_00
		MOV	DS:EdQuit,0
T34_03:		CALL	T80_00
		JC	T34_01
		MOV	DS:EdChng,0
		MOV	DS:EdArc,0
		CALL	T81_00
		CMP	DS:EdQuit,0
		JNZ	T35_02
T34_01:		CMP	DS:EdStat,0
		JZ	T34_02
		CALL	T74_00
		MOV	DL,DS:Columns
		MOV	DH,1
		XOR	BX,BX
		CALL	Window
T34_02:		JMP	T00_20

T35_00:		CMP	DS:EdChng,0		; F10, Esc - quit
		JZ	T35_02
		MOV	DX,OFFSET ReadEdit_T
		MOV	BP,OFFSET SavCn_B
		CALL	Dialog
		CMP	AL,1
		JE	T35_02
		JA	T34_02
T35_01:		MOV	DS:EdQuit,1		; Shift F10 - save & quit
		CMP	DS:EdArc,0
		JNZ	T33_01
		CALL	T80_00
		JC	T34_02
		CALL	T81_00
T35_02:		CALL	HidCur
		MOV	CX,DS:EdShape
		MOV	AH,1
		INT	10h
		MOV	AX,DS:EdKeyBar
		MOV	DS:Clock,AL
		MOV	DS:KeyBar,AH
		MOV	DS:MouseWin,0
		CMP	DS:EdWrite,0
		JZ	T35_03
		MOV	DS,ES:WCB1seg
		MOV	DS:ChgFlg,1
		MOV	DS,ES:WCB2seg
		MOV	DS:ChgFlg,1
T35_03:		JMP	F34_60

T50_00:			; Read string in buffer
		PUSH	DS
		PUSH	SI
		PUSH	DI
		PUSH	DX
		PUSH	CX
		PUSH	BX
		PUSH	AX
		PUSH	ES
		POP	DS
		CMP	DS:EdTxHex,0
		JNZ	T50_05
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		CALL	T61_00
		MOV	DI,OFFSET EditBuf
		MOV	CX,LenEdit-100
		PUSH	SI
		PUSH	CX
		REP	MOVSB
		POP	CX
		POP	SI
		MOV	ES:EdWhole,1
		XOR	DI,DI
		CALL	T63_01
		JC	T50_04
		MOV	AX,SI
		CALL	T53_10
		JC	T50_03
		MOV	DI,SI
		SUB	DI,AX
		CMP	DI,2
		JB	T50_04
		CALL	IsCrLf0
		JNE	T50_02
		DEC	DI
		DEC	DI
T50_02:		CMP	DI,CX
		JBE	T50_04
T50_03:		MOV	DI,CX
		MOV	ES:EdWhole,0
T50_04:		ADD	BX,DI
		ADC	DX,0
		MOV	ES:EdEndBf.Lo,BX
		MOV	ES:EdEndBf.Hi,DX
		MOV	ES:EdSizLn,DI
		MOV	ES:EdUpdat,0
T50_05:		POP	AX
		POP	BX
		POP	CX
		POP	DX
		POP	DI
		POP	SI
		POP	DS
		RETN

T51_00:			; Update line from buffer
		CMP	ES:EdTxHex,0
		JNZ	T51_01
		CMP	ES:EdUpdat,0
		JNZ	T51_02
T51_01:		RETN
T51_02:		PUSH	DS
		PUSH	BP
		PUSH	SI
		PUSH	DI
		PUSH	DX
		PUSH	CX
		PUSH	BX
		PUSH	AX
		PUSH	ES
		POP	DS
		MOV	DS:EdUpdat,0
		MOV	DS:EdChng,1
		MOV	DS:EdFndCur.Hi,0FFFFh	; The offsets change
		MOV	BX,DS:EdEndBf.Lo
		MOV	DX,DS:EdEndBf.Hi
		SUB	BX,DS:EdOffst.Lo
		SBB	DX,DS:EdOffst.Hi
		MOV	CX,DS:EdSizLn
		JNE	T51_10
		CMP	BX,CX
		JA	T51_10
		JB	T51_20
		JMP	T51_40
T51_10:		SUB	BX,CX			; Compress
		SBB	DX,0
		PUSH	DX
		PUSH	BX
		MOV	BX,DS:EdOffst.Lo
		MOV	DX,DS:EdOffst.Hi
		ADD	BX,CX
		ADC	DX,0
		CALL	T61_00
		MOV	BP,DS
		MOV	DI,SI
		MOV	BX,ES:EdEndBf.Lo
		MOV	DX,ES:EdEndBf.Hi
		CALL	T61_00
		MOV	AX,ES:EdLen.Lo
		MOV	CX,ES:EdLen.Hi
		SUB	AX,BX
		SBB	CX,DX
		MOV	DX,CX
		MOV	BX,0FF0h
		CLD
		JMP	T51_30
T51_20:		SUB	CX,BX			; Expand, EdRoom has checked the space
		PUSH	CX
		MOV	BX,ES:EdLen.Lo
		MOV	DX,ES:EdLen.Hi
		ADD	BX,CX
		ADC	DX,0
		CALL	T61_00
		MOV	BP,DS
		SUB	BP,0FFFh
		LEA	DI,[SI+0FFF0h]
		SUB	BX,CX
		SBB	DX,0
		CALL	T61_00
		MOV	AX,DS
		SUB	AX,0FFFh
		MOV	DS,AX
		ADD	SI,0FFF0h
		DEC	SI
		DEC	DI
		POP	AX
		XOR	CX,CX
		NEG	AX
		JE	T51_23
		DEC	CX
T51_23:		PUSH	CX
		PUSH	AX
		SUB	BX,ES:EdEndBf.Lo
		SBB	DX,ES:EdEndBf.Hi
		JB	T51_34
		MOV	AX,BX
		MOV	BX,-0FF0h
		STD
T51_30:		MOV	CX,0FF00h		; Move
		DIV	CX
		PUSH	ES
		MOV	ES,BP
		MOV	CX,AX
		JCXZ	T51_32
T51_31:		PUSH	SI
		PUSH	DI
		PUSH	CX
		MOV	CX,0FF00h
		REP	MOVSB
		POP	CX
		POP	DI
		POP	SI
		MOV	AX,DS
		ADD	AX,BX
		MOV	DS,AX
		ADD	BP,BX
		MOV	ES,BP
		LOOP	T51_31
T51_32:		MOV	CX,DX
		JCXZ	T51_33
		REP	MOVSB
T51_33:		POP	ES
T51_34:		POP	BX
		POP	DX
		SUB	ES:EdLen.Lo,BX
		SBB	ES:EdLen.Hi,DX
T51_40:		CLD				; Update line
		MOV	BX,ES:EdOffst.Lo
		MOV	DX,ES:EdOffst.Hi
		CALL	T61_00
		PUSH	DS
		PUSH	ES
		POP	DS
		POP	ES
		MOV	DI,SI
		MOV	SI,OFFSET EditBuf
		MOV	CX,DS:EdSizLn
		JCXZ	T51_41
		REP	MOVSB
T51_41:		PUSH	DS
		POP	ES
		POP	AX
		POP	BX
		POP	CX
		POP	DX
		POP	DI
		POP	SI
		POP	BP
		POP	DS
		RETN

T53_00:			; Find next line
		PUSH	DX
		PUSH	BX
		PUSH	AX
		PUSH	DS
		PUSH	SI
		INC	DI
		JE	T53_07
		CALL	T63_00
		JC	T53_07
		CMP	ES:EdTxHex,0
		JZ	T53_03
		CALL	T53_10
		JNC	T53_01
		CALL	T60_00
		CALL	T61_00
		CALL	T53_10
T53_01:		TEST	SI,0Fh
		JNE	T53_07
T53_02:		POP	AX
		POP	AX
		JMP	T53_08
T53_03:		CALL	T60_00
		PUSH	DX
		PUSH	BX
T53_04:		CALL	T53_10
		JNC	T53_05
		CALL	T60_00
		CALL	T61_00
		CALL	T53_10
		JNC	T53_05
		MOV	AX,DS
		ADD	AX,0FF0h
		MOV	DS,AX
		JMP	T53_04
T53_05:		CALL	T60_00
		POP	AX
		SUB	BX,AX
		POP	AX
		SBB	DX,AX
		JNE	T53_06
		CMP	BX,1
		JBE	T53_07
T53_06:		CALL	IsCrLf0
		JE	T53_02
T53_07:		POP	SI
		POP	DS
		DEC	DI
		STC
T53_08:		POP	AX
		POP	BX
		POP	DX
		RETN

T53_10:
		PUSH	DI
		PUSH	DX
		PUSH	CX
		PUSH	BX
		PUSH	AX
		CALL	T63_00
		JC	T53_16
		MOV	DI,SI
		CMP	ES:EdTxHex,0
		JZ	T53_11
		OR	SI,0Fh			; Hex
		INC	SI
		JE	T53_15
		CALL	T63_00
		JNC	T53_16
		CALL	T60_00
		SUB	BX,ES:EdLen.Lo
		SUB	SI,BX
		JMP	T53_16
T53_11:		CALL	T60_00			; Text
		MOV	AX,ES:EdLen.Lo
		MOV	CX,ES:EdLen.Hi
		SUB	AX,BX
		SBB	CX,DX
		MOV	CX,0FFFEh
		JNE	T53_12
		ADD	AX,SI
		JC	T53_12
		CMP	AX,CX
		JAE	T53_12
		MOV	CX,AX
T53_12:		CMP	SI,CX
		JAE	T53_14
		LODSW
		CMP	SI,CX
		JA	T53_13
		CALL	IsCrLf
		JE	T53_16
T53_13:		DEC	SI
		JMP	T53_12
T53_14:		CALL	T63_00
		CMC
		JNC	T53_16
T53_15:		MOV	SI,DI
		STC
T53_16:		POP	AX
		POP	BX
		POP	CX
		POP	DX
		POP	DI
		RETN

T54_00:			; Find previous line
		PUSH	BP
		PUSH	DX
		PUSH	CX
		PUSH	BX
		PUSH	AX
		MOV	BX,SI
		MOV	DX,DS
		OR	DI,DI
		JE	T54_15
		MOV	AX,DS
		CMP	ES:EdTxHex,0
		JZ	T54_01
		CMP	AX,ES:EdSeg
		JBE	T54_15
		DEC	AX
		MOV	DS,AX
		JMP	T54_14
T54_01:		CMP	AX,ES:EdSeg
		JA	T54_02
		OR	SI,SI
		JE	T54_15
T54_02:		XOR	BP,BP
		CALL	T60_00
		PUSH	BX
		SUB	SI,2
		JA	T54_08
		JMP	T54_09
T54_03:		CMP	AX,800h
		JBE	T54_04
		MOV	AX,800h
T54_04:		MOV	CX,DS
		SUB	CX,AX
		MOV	DS,CX
		MOV	CL,4
		SHL	AX,CL
		ADD	SI,AX
T54_05:		MOV	AX,DS:[SI-2]
		OR	BP,BP
		JNE	T54_06
		CALL	IsCrLf
		JNE	T54_07
		INC	BP
		MOV	BX,AX
		JMP	T54_07
T54_06:		XCHG	BL,BH
		CMP	AX,BX
		JNE	T54_10
T54_07:		DEC	SI
T54_08:		CMP	SI,2
		JAE	T54_05
T54_09:		MOV	AX,DS
		SUB	AX,ES:EdSeg
		JA	T54_03
		XOR	SI,SI
		DEC	SI
T54_10:		INC	SI
		POP	AX
		MOV	CX,DX
		CALL	T60_00
T54_11:		PUSH	DX
		PUSH	BX
		PUSH	DI
		XOR	DI,DI
		CALL	T61_00
		CALL	T53_00
		CALL	T60_00
		POP	DI
		CMP	DX,CX
		JA	T54_13
		JB	T54_12
		CMP	BX,AX
		JAE	T54_13
T54_12:		POP	BP
		POP	BP
		JMP	T54_11
T54_13:		POP	BX
		POP	DX
		CALL	T61_00
T54_14:		DEC	DI
		JMP	T54_16
T54_15:		MOV	SI,BX
		MOV	DS,DX
		STC
T54_16:		POP	AX
		POP	BX
		POP	CX
		POP	DX
		POP	BP
		RETN

T55_00:			; Next word
		ADD	DI,DX
		MOV	SI,DI
T55_01:		CALL	T55_10
		JAE	T55_03
		INC	SI
		INC	DX
		MOV	AL,ES:[SI]
		CALL	CmpSym
		JE	T55_01
T55_02:		CALL	T55_10
		JAE	T55_03
		INC	SI
		INC	DX
		MOV	AL,ES:[SI]
		CALL	CmpSym
		JNE	T55_02
T55_03:		CMP	SI,DI
		RETN

T55_10:
		CMP	DX,ES:EdSizLn
		JB	T55_11
		CMP	ES:EdWhole,0
		JNZ	T55_11
		CALL	T51_00
		CALL	T50_00
T55_11:		CMP	DX,ES:EdSizLn
		RETN

T56_00:			; Calculate coordinates
		CALL	T61_00
T56_01:		MOV	ES:EdOffst.Lo,BX
		MOV	ES:EdOffst.Hi,DX
		MOV	ES:EdLine,DI
		CALL	T53_00
		JC	T56_02
		CALL	T60_00
		CMP	DX,CX
		JB	T56_01
		JA	T56_02
		CMP	BX,AX
		JBE	T56_01
T56_02:		PUSH	ES
		POP	DS
		CALL	T50_00
		SUB	AX,DS:EdOffst.Lo
		SBB	CX,DS:EdOffst.Hi
		JE	T56_03
		MOV	AX,0FFFFh
T56_03:		PUSH	AX
		CALL	T57_00
		MOV	AX,DS:EdSizLn
		SUB	AX,CX
		POP	BX
		CMP	BX,AX
		JBE	T56_04
		MOV	BX,AX
T56_04:		MOV	DS:EdCursr,BX
		RETN

T57_00:			; Calculate cursor position
		MOV	DX,LenEdit-100
T57_01:		MOV	CX,ES:EdSizLn
		JMP	T57_03
T57_02:		MOV	AX,ES:EdCursr
		CMP	ES:EdTxHex,0
		JNZ	T57_07
		MOV	CX,AX
		MOV	DX,0FFFFh
T57_03:		XOR	BX,BX
		JCXZ	T57_06
		MOV	SI,OFFSET EditBuf
T57_04:		LODS	BYTE PTR ES:[SI]
		CMP	AL,9
		MOV	AX,BX
		JNE	T57_05
		OR	BX,7
T57_05:		INC	BX
		CMP	BX,DX
		JAE	T57_07
		LOOP	T57_04
T57_06:		MOV	AX,BX
T57_07:		RETN

T60_00:			; DS:SI -> DX BX
		PUSH	CX
		MOV	CL,4
		MOV	BX,DS
		SUB	BX,ES:EdSeg
		MOV	DL,BH
		MOV	DH,0
		SHL	BX,CL
		SHR	DX,CL
		ADD	BX,SI
		ADC	DX,0
		POP	CX
		RETN

T62_00:			; Address of first line of screen
		MOV	BX,ES:EdFirst.Lo
		MOV	DX,ES:EdFirst.Hi
T61_00:		PUSH	DX			; DX BX -> DS:SI
		PUSH	CX
		PUSH	AX
		MOV	SI,BX
		AND	SI,0Fh
		MOV	AX,BX
		MOV	CL,4
		SHR	AX,CL
		SHL	DL,CL
		OR	AH,DL
		ADD	AX,ES:EdSeg
		MOV	DS,AX
		POP	AX
		POP	CX
		POP	DX
		RETN

T63_00:			; Last byte ?
        CALL	T60_00
T63_01:		CMP	DX,ES:EdLen.Hi
		JNE	T63_02
		CMP	BX,ES:EdLen.Lo
T63_02:		CMC
		RETN

;---------------------------------------------------------------
;	Clear line #AL of the window
;	Return:	   DI - its offset in ScreenBuf
;		BH,BL - its coordinates
;---------------------------------------------------------------
T70_00:		PUSH	AX
		MOV	BX,ES:EdBase
		ADD	BH,AL
		MOV	CL,ES:EdSize.X
		MOV	CH,0
		MOV	AH,Back_C
		CALL	Color
		PUSH	ES
		CALL	BasAdr
		PUSH	DI
		MOV	AL,' '
		REP	STOSW
		POP	DI
		POP	ES
		POP	AX
		RETN

;---------------------------------------------------------------
;	Scroll the window from line #AL
;		   AH - 6=up, 7=down
;		BH,BL - first line to be overwritten
;---------------------------------------------------------------
T71_00:		PUSH	AX
		MOV	CL,ES:EdSize.Y
		SUB	CL,AL
		MOV	CH,0
		DEC	CX
		JCXZ	T71_03
		MOV	DL,ES:Columns
		MOV	DH,0
		ADD	DX,DX
		CMP	AH,6
		JE	T71_01
		NEG	DX
T71_01:		MOV	AL,ES:EdSize.X
		MOV	AH,0
		PUSH	DS
		PUSH	ES
		PUSH	AX
		CALL	BasAdr
		PUSH	ES
		POP	DS
		POP	BX
		MOV	SI,DI
		ADD	SI,DX
T71_02:		PUSH	DI
		PUSH	SI
		PUSH	CX
		MOV	CX,BX
		REP	MOVSW
		POP	CX
		POP	SI
		POP	DI
		ADD	SI,DX
		ADD	DI,DX
		LOOP	T71_02
		POP	ES
		POP	DS
		MOV	AH,Back_C
		CALL	Color
		MOV	BH,AH
		POP	AX
		PUSH	AX
		MOV	CX,ES:EdBase
		MOV	DX,ES:EdSize
		ADD	DX,CX
		SUB	DX,101h
		ADD	CH,AL
		MOV	AL,1
		CALL	Int10m
T71_03:		POP	AX
		RETN

;---------------------------------------------------------------
;	Output line #AL
;		DS:SI - begin, DS:BP - end
;---------------------------------------------------------------
T72_00:		PUSH	BP
		PUSH	SI
		PUSH	DI
		PUSH	DX
		PUSH	CX
		PUSH	BX
		PUSH	AX
		CALL	T70_00
		CMP	ES:EdTxHex,0
		JNZ	T72_10
		XOR	DX,DX			; Text edit
		CMP	BP,2
		JB	T72_01
		DEC	BP
		DEC	BP
		MOV	AX,DS:[BP]
		CALL	IsCrLf
		JE	T72_01
		INC	BP
		INC	BP
T72_01:		CMP	SI,BP
		JAE	T72_04
		LODSB
		CMP	AL,9
		JNE	T72_02
		OR	DL,7
		MOV	AL,' '
T72_02:		MOV	BX,DX
		INC	DX
		SUB	BX,ES:EdCol0
		JB	T72_01
		CMP	BL,ES:EdSize.X
		JAE	T72_03
		ADD	BX,BX
		PUSH	ES
		MOV	ES,ES:ScreenBuf
		MOV	ES:[DI+BX],AL
		POP	ES
		JMP	T72_01
T72_03:		MOV	AH,Arrow_C
		CALL	Color
		MOV	AL,1Ah
		MOV	BL,ES:EdSize.X
		MOV	BH,0
		DEC	BX
		ADD	BX,BX
		PUSH	ES
		MOV	ES,ES:ScreenBuf
		MOV	ES:[DI+BX],AX
		POP	ES
T72_04:		CMP	ES:EdCol0,0
		JE	T72_14
		MOV	AH,Arrow_C
		CALL	Color
		MOV	AL,1Bh
		PUSH	ES
		MOV	ES,ES:ScreenBuf
		MOV	ES:[DI],AX
		POP	ES
		JMP	T72_14
T72_10:		INC	DI			; Hex edit
		INC	DI
		CALL	T60_00
		MOV	AL,DH
		CALL	EdHex
		MOV	AL,DL
		CALL	EdHex
		MOV	AL,BH
		CALL	EdHex
		MOV	AL,BL
		CALL	EdHex
		ADD	DI,2*2
		LEA	BX,[DI+2*52]
		MOV	CX,16
T72_11:		CMP	SI,BP
		JAE	T72_14
		LODSB
		PUSH	AX
		CMP	AL,0
		JNE	T72_12
		MOV	AL,'.'
T72_12:		PUSH	ES
		MOV	ES,ES:ScreenBuf
		MOV	ES:[BX],AL
		POP	ES
		POP	AX
		INC	BX
		INC	BX
		CALL	EdHex
		INC	DI
		INC	DI
		MOV	AL,CL
		AND	AL,3
		CMP	AL,1
		JNE	T72_13
		INC	DI
		INC	DI
T72_13:		LOOP	T72_11
T72_14:		POP	AX
		POP	BX
		POP	CX
		POP	DX
		POP	DI
		POP	SI
		POP	BP
		RETN

;---------------------------------------------------------------
;	Output byte AL in hex to ScreenBuf:DI
;---------------------------------------------------------------
EdHex:		CALL	HexByt
		PUSH	ES
		MOV	ES,ES:ScreenBuf
		MOV	ES:[DI],AL
		MOV	ES:[DI+2],AH
		POP	ES
		ADD	DI,4
		RETN

;---------------------------------------------------------------
;	Output string DS:SI, the colors stay
;		BH,BL - coordinates
;		   CX - length (EdPutN)
;---------------------------------------------------------------
EdPut:		MOV	CX,0FFFFh
EdPutN:		PUSH	ES
		CALL	BasAdr
EdPut1:		LODSB
		CMP	AL,0
		JE	EdPut2
		STOSB
		INC	DI
		LOOP	EdPut1
EdPut2:		POP	ES
		RETN

T73_00:			; Output current line
		PUSH	DX
		PUSH	BX
		CALL	T73_10
		CALL	Window
		POP	BX
		POP	DX
		RETN

T73_10:
		PUSH	DS
		PUSH	BP
		PUSH	SI
		PUSH	DI
		PUSH	CX
		PUSH	AX
		PUSH	ES
		POP	DS
		MOV	AX,DS:EdLine
		SUB	AX,DS:EdLin0
		MOV	BX,DS:EdBase
		ADD	BH,AL
		MOV	DL,DS:EdSize.X
		MOV	DH,1
		PUSH	DX
		PUSH	BX
		CMP	DS:EdTxHex,0
		JNZ	T73_12
		PUSH	AX			; Text
		MOV	BX,DS:EdSizLn
		SUB	BX,DS:EdCursr
		MOV	AL,DS:EdSize.X
		MOV	AH,0
		ADD	AX,DS:EdCol0
		SUB	AX,DS:EdCol
		CMP	BX,AX
		JAE	T73_11
		CMP	DS:EdWhole,0
		JNZ	T73_11
		CALL	T51_00
		CALL	T50_00
T73_11:		MOV	SI,OFFSET EditBuf
		MOV	BP,DS:EdSizLn
		ADD	BP,SI
		POP	AX
		CALL	T70_00
		CMP	SI,BP
		JB	T73_13
		JMP	T73_14
T73_12:		MOV	BX,DS:EdOffst.Lo	; Hex
		MOV	DX,DS:EdOffst.Hi
		CALL	T61_00
		MOV	BP,SI
		CALL	T53_10
		XCHG	BP,SI
T73_13:		CALL	T72_00
T73_14:		POP	BX
		POP	DX
		POP	AX
		POP	CX
		POP	DI
		POP	SI
		POP	BP
		POP	DS
		RETN

;---------------------------------------------------------------
;	Put file name to status line
;---------------------------------------------------------------
T74_00:		MOV	SI,OFFSET SourceFile
		MOV	DI,OFFSET TmpBuf
		PUSH	DI
		CALL	strcpy
		POP	SI
		MOV	AX,31
		CALL	ShrtLin
		PUSH	ES
		MOV	BX,7
		CALL	BasAdr
		MOV	AL,' '
		MOV	CX,31
T74_01:		STOSB
		INC	DI
		LOOP	T74_01
		POP	ES
		MOV	BX,7
		JMP	EdPut

;---------------------------------------------------------------
;	Output number CX+1 to status line
;		   BX - column
;---------------------------------------------------------------
T75_00:		PUSH	BX
		INC	CX
		XOR	BX,BX
		MOV	DI,OFFSET TmpBuf
		PUSH	DI
		MOV	AL,0
		CALL	Number
		MOV	CX,5
		MOV	AL,' '
		REP	STOSB
		POP	SI
		POP	BX
		MOV	CX,5
		JMP	EdPutN

;---------------------------------------------------------------
;	Find out if SourceFile is a menu or extension file, and
;	leave room for the hints
;---------------------------------------------------------------
T64_00:		MOV	DS:EdHelp,0
		CMP	DS:EdSize.X,80
		JB	T64_02
		CMP	DS:EdSize.Y,20
		JB	T64_02
		MOV	SI,OFFSET SourceFile
		CALL	CutPath
		MOV	DI,SI
		MOV	BL,1
		MOV	SI,OFFSET Menu_F
		CALL	T65_00
		JE	T64_01
		INC	BX
		MOV	SI,OFFSET Ext_F
		CALL	T65_00
		JE	T64_01
		MOV	SI,OFFSET ViewE_F
		CALL	T65_00
		JE	T64_01
		MOV	SI,OFFSET EditE_F
		CALL	T65_00
		JNE	T64_02
T64_01:		MOV	DS:EdHelp,BL
		SUB	DS:EdSize.Y,10
T64_02:		RETN

;---------------------------------------------------------------
;	Compare names, upper and lower case are the same
;		CS:SI - in Dgroup
;		ES:DI
;---------------------------------------------------------------
T65_00:		PUSH	DS
		PUSH	DI
		MOV	DS,CS:SubsSeg
T65_01:		LODSB
		CALL	UpCase
		MOV	AH,AL
		MOV	AL,ES:[DI]
		INC	DI
		CALL	UpCase
		CMP	AL,AH
		JNE	T65_02
		CMP	AL,0
		JNE	T65_01
T65_02:		POP	DI
		POP	DS
		RETN

;---------------------------------------------------------------
;	Hints for menu and extension files, in the left 80 columns
;---------------------------------------------------------------
T76_00:		MOV	CX,10
		MOV	AL,DS:EdSize.Y
T76_02:		PUSH	CX
		CALL	T70_00
		POP	CX
		INC	AX
		LOOP	T76_02
		MOV	BX,DS:EdBase
		ADD	BH,DS:EdSize.Y
		PUSH	BX
		MOV	AL,0DCh			; Lower half block
		CALL	T76_10
		INC	BH
		MOV	AH,HlpMn_C
		CALL	Color
		MOV	CX,1
		MOV	DX,76
		MOV	DI,6
		CALL	BoxDubl
		MOV	AL,0DFh			; Upper half block
		CALL	T76_10
		POP	BX
		PUSH	BX
		MOV	SI,OFFSET EdHint1_S
		CMP	DS:EdHelp,1
		JE	T76_01
		MOV	SI,OFFSET EdHint2_S
T76_01:		PUSH	CS
		POP	DS
		MOV	BP,OFFSET EdHint_P
		INC	BH
		MOV	BL,40
		CALL	CntLine
		INC	BH
		MOV	BL,3
		CALL	T76_20
		MOV	SI,OFFSET EdHint_S
		MOV	BL,46
		CALL	T76_20
		PUSH	ES
		POP	DS
		POP	BX
		MOV	DL,DS:EdSize.X
		MOV	DH,10
		JMP	T76_30

T76_10:		MOV	AH,HlBrd_C		; Line of characters AL
		CALL	Color
		MOV	CX,80
		PUSH	ES
		CALL	BasAdr
		REP	STOSW
		POP	ES
		RETN

T76_20:		PUSH	BX			; Six lines of text
		MOV	CX,6
T76_21:		MOV	AL,76			; Limit, 0FFh would only count
		CALL	NgLine
		INC	BH
		LOOP	T76_21
		POP	BX
		RETN

T76_30:		CALL	Window
		RETN

;---------------------------------------------------------------
;	If the main extension file was saved, use it at once
;---------------------------------------------------------------
T81_00:		CMP	DS:EdHelp,2
		JNE	T81_03
		MOV	SI,OFFSET Ext_F
		MOV	DI,OFFSET LineBuf3
		PUSH	DI
		CALL	MainFil
		POP	SI
		MOV	DI,OFFSET LineBuf1
		CALL	TrueName
		JC	T81_03
		MOV	SI,OFFSET SourceFile
		MOV	DI,OFFSET LineBuf2
		CALL	TrueName
		JC	T81_03
		CALL	StrLen
		MOV	SI,OFFSET LineBuf1
		REPE	CMPSB
		JNE	T81_03
		MOV	DI,OFFSET MainExt
		MOV	CX,DS:ArchPoint
		SUB	CX,DI
		JBE	T81_03
		CMP	DS:EdLen.Hi,0
		JNE	T81_02
		MOV	DL,0			; Is there room for it ?
		CALL	T82_00
		CMP	BX,CX
		JA	T81_02
		MOV	DL,1
		CALL	T82_00
		SUB	CX,BX			; Fill up the old place
		ADD	DI,BX
		MOV	AL,1Ah
		REP	STOSB
		RETN
T81_02:		MOV	DX,OFFSET ReadEdit_T
		MOV	BP,OFFSET ExtNew_B
		CALL	Dialog
T81_03:		RETN

;---------------------------------------------------------------
;	Copy the text as ReadExt in VC.ASM does: without comments
;	and empty lines, a tab for an indent, 1Ah at the end
;		ES:DI - buffer
;		   DL - 0 = only count
;	Return:	   BX - length
;---------------------------------------------------------------
T82_00:		PUSH	CX
		PUSH	DS
		MOV	CX,ES:EdLen.Lo
		MOV	DS,ES:EdSeg
		XOR	SI,SI
		XOR	BX,BX
T82_01:		CALL	T82_10			; Begin of a line
		CMP	AL,13
		JE	T82_01
		CMP	AL,10
		JE	T82_01
		CMP	AL,1Ah
		JE	T82_07
		CMP	AL,"'"
		JNE	T82_04
T82_03:		CALL	T82_10			; Comment
		CMP	AL,13
		JE	T82_01
		CMP	AL,10
		JE	T82_01
		CMP	AL,1Ah
		JNE	T82_03
		JMP	T82_07
T82_04:		CMP	AL,' '
		JE	T82_05
		CMP	AL,9
		JNE	T82_06
T82_05:		CALL	T82_10			; Indent
		CMP	AL,' '
		JE	T82_05
		CMP	AL,9
		JE	T82_05
		CMP	AL,13
		JE	T82_01
		CMP	AL,10
		JE	T82_01
		CMP	AL,1Ah
		JE	T82_07
		MOV	AH,AL
		MOV	AL,9
		CALL	T82_20
		MOV	AL,AH
T82_06:		CALL	T82_20
		CMP	AL,13
		JE	T82_01
		CMP	AL,10
		JE	T82_01
		CALL	T82_10
		CMP	AL,1Ah
		JNE	T82_06
T82_07:		CALL	T82_20
		POP	DS
		POP	CX
		RETN

T82_10:		MOV	AL,1Ah			; Next character
		JCXZ	T82_11
		DEC	CX
		LODSB
T82_11:		RETN

T82_20:		OR	DL,DL			; Put character
		JZ	T82_21
		MOV	ES:[BX+DI],AL
T82_21:		INC	BX
		RETN

;---------------------------------------------------------------
;	Free space for the text
;	Return:	DX BX - bytes
;---------------------------------------------------------------
EdFree:		PUSH	AX
		PUSH	CX
		PUSH	SI
		MOV	AX,ES:EdSpace
		ADD	AX,ES:EdSeg
		MOV	DS,AX
		XOR	SI,SI
		CALL	T60_00
		PUSH	ES
		POP	DS
		SUB	BX,DS:EdLen.Lo
		SBB	DX,DS:EdLen.Hi
		CMP	DS:EdTxHex,0
		JNZ	EdFree1
		MOV	AX,DS:EdEndBf.Lo	; The line is not written back yet
		MOV	CX,DS:EdEndBf.Hi
		SUB	AX,DS:EdOffst.Lo
		SBB	CX,DS:EdOffst.Hi
		SUB	AX,DS:EdSizLn
		SBB	CX,SI
		ADD	BX,AX
		ADC	DX,CX
EdFree1:	POP	SI
		POP	CX
		POP	AX
		RETN

;---------------------------------------------------------------
;	Is there room for more text ?
;		   CX - bytes
;	Return:	   CY - no; it beeps
;---------------------------------------------------------------
EdRoom:		PUSH	DX
		PUSH	BX
		CALL	EdFree
		OR	DX,DX
		JNE	EdRoom1
		CMP	CX,BX
		JB	EdRoom1
		CALL	Beep
		STC
		JMP	EdRoom2
EdRoom1:	CLC
EdRoom2:	POP	BX
		POP	DX
		RETN

;---------------------------------------------------------------
;	Is there a line end ?
;		DS:SI - behind it (IsCrLf0)
;		DS:SI - before it (IsCrLfS)
;		   AX - characters (IsCrLf)
;	Return:	   ZF - yes
;---------------------------------------------------------------
IsCrLf0:	DEC	SI
		DEC	SI
IsCrLfS:	LODSW
IsCrLf:		CMP	AX,0D0Ah
		JE	IsCrLf1
		CMP	AX,0A0Dh
IsCrLf1:	RETN

;---------------------------------------------------------------
;	Previous word
;		   DI - begin of the line, DX - position
;	Return:	   DI - begin of the word, DX - its position
;		   SI - the old position
;		   ZF - it is the same
;---------------------------------------------------------------
EdPrevWord:	ADD	DI,DX
		MOV	SI,DI
T58_01:		OR	DX,DX
		JE	T58_03
		DEC	DI
		DEC	DX
		MOV	AL,ES:[DI]
		CALL	CmpSym
		JE	T58_01
T58_02:		OR	DX,DX
		JE	T58_03
		MOV	AL,ES:[DI-1]
		CALL	CmpSym
		JE	T58_03
		DEC	DI
		DEC	DX
		JMP	T58_02
T58_03:		CMP	SI,DI
		RETN

;---------------------------------------------------------------
;	Save file
;	Return:	   CY - not saved
;---------------------------------------------------------------
T80_00:		CALL	T51_00
		CALL	T50_00
		MOV	BX,500h
		MOV	DX,OFFSET ReadEdit_T
		MOV	BP,OFFSET SavFi_P
		CALL	DialBox
		CALL	Window
		MOV	DX,OFFSET SourceFile
		CALL	ChgDisk
		JC	T80_06
		MOV	AX,4300h
		CALL	Intr21
		JNC	T80_14
		CMP	AX,WORD PTR 2		; No such file
		JE	T80_15
		CMP	AX,WORD PTR 3		; DOSLFN says it so
		JNE	T80_03
T80_15:		XOR	CX,CX
		JMP	T80_01
T80_14:		CALL	EdFits			; Keep the old file if the new one
		JC	T80_05			; has no room
T80_01:		AND	CX,3Fh
		OR	CL,20h
		MOV	BX,CX
		TEST	CL,1
		JZ	T80_02
		PUSH	BX
		MOV	DX,OFFSET ReadEdit_T
		MOV	BP,OFFSET SavRO_B
		CALL	Dialog
		POP	BX
		JNE	T80_06
		MOV	DX,OFFSET SourceFile
		MOV	CX,BX
		AND	CL,0FEh
		MOV	AX,4301h
		CALL	Intr21
		JC	T80_03
		MOV	DS:EdWrite,1
		MOV	CX,BX
		AND	CL,0FEh
T80_02:		MOV	DX,OFFSET SourceFile
		MOV	AH,3Ch
		CALL	Intr21
		JNC	T80_07
T80_03:		CMP	AX,WORD PTR 0FFh	; Do not leave a part of the file
		JNE	T80_04
		MOV	DX,OFFSET SourceFile
		MOV	AH,41h
		CALL	Intr21
		JNC	T80_05
T80_04:		CMP	AX,WORD PTR ErrFail
		JE	T80_06
T80_05:		MOV	DX,OFFSET ReadEdit_T
		MOV	BP,OFFSET SavEr_B
		CALL	Dialog
T80_06:		STC
		JMP	T80_13
T80_07:		MOV	DS:EdWrite,1
		PUSH	BX			; Attributes
		MOV	BX,AX
		MOV	AX,4400h
		CALL	Intr21
		JC	T80_11
		TEST	DL,80h
		JZ	T80_08
		POP	CX			; A device has none
		MOV	CX,0FFFFh
		PUSH	CX
		TEST	DL,2			; Not over the editor on the screen
		JZ	T80_08
		MOV	AX,5
		STC
		JMP	T80_11
T80_08:		MOV	SI,DS:EdLen.Lo
		MOV	DI,DS:EdLen.Hi
		MOV	DS,DS:EdSeg
T80_09:		MOV	AX,SI
		OR	AX,DI
		JE	T80_11
		MOV	CX,0FF00h
		OR	DI,DI
		JNE	T80_10
		CMP	SI,CX
		JAE	T80_10
		MOV	CX,SI
T80_10:		XOR	DX,DX
		MOV	AH,40h
		CALL	Intr21
		JC	T80_11
		CMP	AX,CX
		MOV	AX,0FFh
		STC
		JNE	T80_11
		MOV	AX,DS
		ADD	AX,WORD PTR 0FF0h
		MOV	DS,AX
		SUB	SI,CX
		SBB	DI,0
		JMP	T80_09
T80_11:		PUSH	ES
		POP	DS
		POP	CX
		PUSH	AX			; Result of writing
		PUSHF
		MOV	AH,3Eh
		CALL	Intr21
		POP	BX
		POP	DI
		JC	T80_12
		MOV	AX,DI
		PUSH	BX
		POPF
		JC	T80_12
		INC	CX
		JCXZ	T80_13
		DEC	CX
		MOV	DX,OFFSET SourceFile
		MOV	AX,4301h
		CALL	Intr21
		JNC	T80_13
		CMP	AX,WORD PTR 5
		JE	T80_13
T80_12:		JMP	T80_03
T80_13:		PUSHF
		CALL	ResWin
		CALL	Window
		POPF
		RETN

;---------------------------------------------------------------
;	Is there room on the disk to write the text over SourceFile ?
;	Return:	   CY - no
;---------------------------------------------------------------
EdFits:		PUSH	BP
		PUSH	CX
		SUB	SP,12			; Cluster, total, free
		MOV	BP,SP
		MOV	DX,OFFSET SourceFile	; Size of the old file
		MOV	AX,3D00h
		CALL	Intr21
		JC	EdFit3
		MOV	BX,AX
		XOR	CX,CX
		XOR	DX,DX
		MOV	AX,4202h
		CALL	Intr21
		PUSHF
		PUSH	AX
		MOV	AH,3Eh
		CALL	Intr21
		POP	AX
		POPF
		JC	EdFit3
		CMP	DX,DS:EdLen.Hi
		JA	EdFit3
		JB	EdFit1
		CMP	AX,DS:EdLen.Lo
		JAE	EdFit3
EdFit1:		PUSH	DX
		PUSH	AX
		MOV	AL,DS:SourceFile[0]
		CMP	DS:SourceFile[1],':'
		JE	EdFit2
		MOV	AL,DS:DosPath[0]
EdFit2:		CALL	UpCase
		MOV	DI,BP
		PUSH	ES
		PUSH	SS			; The stack has its own segment
		POP	ES
		CALL	GetDiskInfo
		POP	ES
		POP	AX
		POP	DX
		JC	EdFit3
		CMP	WORD PTR [BP+10],0
		JNE	EdFit3
		MOV	CX,[BP+0]
		OR	CX,[BP+2]
		JE	EdFit3
		CALL	EdClust
		MOV	SI,CX
		MOV	AX,DS:EdLen.Lo
		MOV	DX,DS:EdLen.Hi
		CALL	EdClust
		SUB	CX,SI
		CMP	[BP+8],CX
		JMP	EdFit4
EdFit3:		CLC				; Not known: try
EdFit4:		LAHF
		ADD	SP,12
		SAHF
		POP	CX
		POP	BP
		RETN

;---------------------------------------------------------------
;	Number of clusters
;		DX:AX - bytes, less than 1M
;		SS:BP - size of a cluster (DD)
;	Return:	   CX
;---------------------------------------------------------------
EdClust:	XOR	CX,CX
EdClu1:		MOV	BX,AX
		OR	BX,DX
		JE	EdClu2
		INC	CX
		SUB	AX,[BP+0]
		SBB	DX,[BP+2]
		JNC	EdClu1
EdClu2:		RETN

;---------------------------------------------------------------
;	Delete the file that was extracted for the editor
;---------------------------------------------------------------
EdDelTemp:	CMP	DS:EdArc,1
		JNE	EdDel1
		MOV	AX,0FFFFh
		XCHG	AX,DS:TempDirNumb
		MOV	SI,OFFSET SourceFile
		CALL	DelTempArcFile
EdDel1:		RETN
