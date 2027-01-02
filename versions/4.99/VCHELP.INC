;---------------------------------------------------------------
;		Help
;
;	Shows VC.HLP, a Norton Guide which tools/vchelp.py makes
;	from VCHELP.TXT. HlpPage is the topic, 0 - the index.
;---------------------------------------------------------------

HelpWidth	EQU	62			; Length of lines
HelpRoot	EQU	194h			; Offset of the index in the header

		.CONST
Help_F		DB	'vc.hlp',0
HelpHead_S	DB	HelpVer,0
HelpHead_L	EQU	$ - HelpHead_S
Help_S		DB	' Help ',0
HelpKeys1_S	DB	'^bEnter^b Open   ^bEsc^b Quit',0
HelpKeys2_S	DB	'^b',1Bh,'^b Previous   ^b',1Ah,'^b Next   ^bBackSpace^b Index   ^bEsc^b Quit',0
HelpErr_S	DB	"Can't read the help file",0
HelpErrVer_S	DB	'of this version.',0

		.DATA
Help_T		DW	4800h, HelpUp
		DW	5000h, HelpDown
		DW	4900h, HelpPgUp
		DW	5100h, HelpPgDn
		DW	4700h, HelpHome
		DW	4F00h, HelpEnd
		DW	000Dh, HelpEnter
		DW	4D00h, HelpNext
		DW	4B00h, HelpPrev
		DW	0008h, HelpIndex
		DW	001Bh, HelpQuit
		DW	4400h, HelpQuit
		DW	0
HelpErr_T	DW	Help_S
Help_P		DB	Help_C, HlpRe_C, HlpBo_C, HlpUn_C
HelpCur_P	DB	HlpRe_C, HlpRe_C, HlpRe_C, HlpRe_C
HelpErr_P	DB	Err_C, ErInv_C, ErInv_C, 0
		DW	Inc0_S
		DW	HelpErr_S
		DW	HelpErrVer_S
		DW	Ok_S
		DW	0
HelpErr_B	BOXHD	< HelpErr_P, 900h, 0, Dialog_K, Def_M, None_H, 2 >
		BOXMN	< w_Button, 0,0,0,0, 4FEh, OkMn_D, 0 >
		DB	0

		.CODE
;---------------------------------------------------------------
;	Help about HlpPage. Keeps all registers
;---------------------------------------------------------------
Help		PROC	FAR	USES	AX BX CX DX SI DI DS ES
		PUSH	BP			; TASM allows only 8 in USES
		CLD
		MOV	DS,CS:SubsSeg
		MOV	DS,DS:DataSegment
		PUSH	DS
		POP	ES
		CMP	DS:HlpPage,None_H	; Also if help is on the screen
		JE	@@Exit
		MOV	AH,0Fh			; Save cursor
		INT	10h
		MOV	AH,3
		INT	10h
		PUSH	DX
		MOV	AL,DS:HlpPage
		MOV	AH,DS:BlockCritErrBox
		PUSH	AX
		MOV	DS:BlockCritErrBox,1
		XOR	AX,AX			; Find file waits
		XCHG	AX,DS:TaskStack
		PUSH	AX
		CALL	HelpRun
		POP	DS:TaskStack
		POP	AX
		MOV	DS:HlpPage,AL
		MOV	DS:BlockCritErrBox,AH
		POP	AX
		CALL	gotoxy
  @@Exit:	POP	BP
		RET
Help		ENDP

HelpRun:	CALL	HidCur
		MOV	SI,OFFSET Help_F
		MOV	DI,OFFSET HlpText
		MOV	DX,DI
		CALL	MainFil
		CALL	ChgDisk
		JC	HelpError
		MOV	AL,40h
		CALL	OpenFil
		JC	HelpError
		MOV	DS:HlpHandle,AX
		MOV	BX,AX			; Is it for this version ?
		MOV	CX,HelpRoot+4
		MOV	DX,OFFSET HlpText
		CALL	HelpGet
		JC	HelpBad
		PUSH	DS
		MOV	DS,CS:SubsSeg
		MOV	SI,OFFSET HelpHead_S
		MOV	DI,OFFSET HlpText+8
		MOV	CX,HelpHead_L
		REPE	CMPSB
		POP	DS
		JNE	HelpBad
		MOV	AX,WORD PTR DS:HlpText[HelpRoot]
		XOR	AX,1A1Ah
		MOV	DS:HlpRoot.Lo,AX
		MOV	AX,WORD PTR DS:HlpText[HelpRoot+2]
		XOR	AX,1A1Ah
		MOV	DS:HlpRoot.Hi,AX
		MOV	DS:HlpSel,0
		MOV	DS:HlpTop,0
		MOV	AL,DS:HlpPage
		CALL	HelpLoad
		JC	HelpBad
		MOV	DS:HlpPage,None_H
		MOV	BL,DS:Columns		; Window
		SUB	BL,HelpWidth+10
		SHR	BL,1
		MOV	BH,2
		MOV	DL,HelpWidth+12
		MOV	DH,DS:Lines
		SUB	DH,3
		MOV	DS:HlpBase,BX
		MOV	DS:HlpSize,DX
		CALL	SavWin
		MOV	AH,Help_C
		CALL	Color
		CALL	MinBox
		MOV	DS,CS:SubsSeg
		INC	BH
		ADD	BL,(HelpWidth+12)/2
		MOV	SI,OFFSET Help_S
		MOV	DX,OFFSET HelpErr_T
		MOV	BP,OFFSET Help_P
		CALL	CntLine
		PUSH	ES
		POP	DS

HelpShow:	CALL	HelpDraw		; Main loop
HelpInput:	MOV	AL,Dialog_K
		CALL	Input
		CMP	AH,0FCh
		JE	HelpMouse
		MOV	SI,OFFSET Help_T
		CALL	Case
		JMP	HelpInput

HelpBad:	MOV	BX,DS:HlpHandle
		MOV	AH,3Eh
		CALL	Intr21
HelpError:	MOV	DX,OFFSET HelpErr_T
		MOV	BP,OFFSET HelpErr_B
		CALL	Dialog
		RETN

HelpUp:		MOV	AX,-1
		JMP	HelpMove
HelpDown:	MOV	AX,1
		JMP	HelpMove
HelpPgUp:	CALL	HelpLines
		NEG	AX
		JMP	HelpMove
HelpPgDn:	CALL	HelpLines
HelpMove:	CMP	DS:HlpTopic,0
		JNE	HelpMove1
		ADD	DS:HlpSel,AX
		JMP	HelpShow
HelpMove1:	ADD	DS:HlpTop,AX
		JMP	HelpShow

HelpHome:	XOR	AX,AX
		JMP	HelpSet
HelpEnd:	MOV	AX,DS:HlpLins
HelpSet:	MOV	DS:HlpTop,AX
		CMP	DS:HlpTopic,0
		JNE	HelpSet1
		MOV	DS:HlpSel,AX
HelpSet1:	JMP	HelpShow

HelpEnter:	CMP	DS:HlpTopic,0
		JNE	HelpNext
HelpOpen:	MOV	AX,DS:HlpSel
		INC	AX
		JMP	HelpGo
HelpNext:	MOV	AL,DS:HlpTopic
		CMP	AL,0
		JE	HelpInput
		INC	AX
		CMP	AL,DS:HlpCount
		JBE	HelpGo
		MOV	AL,1
		JMP	HelpGo
HelpPrev:	MOV	AL,DS:HlpTopic
		CMP	AL,0
		JE	HelpInput
		DEC	AX
		CMP	AL,0
		JNE	HelpGo
		MOV	AL,DS:HlpCount
		JMP	HelpGo
HelpIndex:	MOV	AL,0
HelpGo:		CALL	HelpLoad
		JNC	HelpShow
		CALL	Beep

HelpQuit:	CALL	ResWin
		CALL	Window
		MOV	BX,DS:HlpHandle
		MOV	AH,3Eh
		CALL	Intr21
		RETN

HelpMouse:	CALL	GetMous
		JZ	HelpInput
		MOV	SI,CX
HelpMouse1:	CALL	Yield			; Until it is released
		CALL	GetMous
		JNZ	HelpMouse1
		MOV	CX,SI
		MOV	BX,DS:HlpBase
		MOV	DX,DS:HlpSize
		CALL	InWind
		JC	HelpQuit
		CMP	DS:HlpTopic,0
		JNE	HelpInput
		CALL	HelpLines
		SUB	CH,BH
		SUB	CH,2
		JB	HelpInput
		CMP	CH,AL
		JAE	HelpInput
		MOV	AL,CH
		MOV	AH,0
		ADD	AX,DS:HlpTop
		CMP	AX,DS:HlpLins
		JAE	HelpInput
		CMP	AX,DS:HlpSel
		JE	HelpOpen
		MOV	DS:HlpSel,AX
		JMP	HelpShow

;---------------------------------------------------------------
;	Number of lines in the window
;	Return:	   AX
;---------------------------------------------------------------
HelpLines:	MOV	AL,DS:HlpSize.Y
		SUB	AL,6
		MOV	AH,0
		RETN

;---------------------------------------------------------------
;	Load topic
;		   AL - number, 0 - index
;	Return:	   CY - error
;---------------------------------------------------------------
HelpLoad:	PUSH	AX
		MOV	AX,DS:HlpRoot.Lo
		MOV	DS:HlpPos.Lo,AX
		MOV	AX,DS:HlpRoot.Hi
		MOV	DS:HlpPos.Hi,AX
		CALL	HelpRead
		POP	AX
		JC	HelpLoad3
		MOV	CX,DS:HlpLins
		MOV	DS:HlpCount,CL
		CMP	AL,CL
		JBE	HelpLoad1
		MOV	AL,0
HelpLoad1:	MOV	DS:HlpTopic,AL
		CMP	AL,0
		JE	HelpLoad3
		MOV	DS:HlpTop,0
		DEC	AX
		MOV	AH,0
		MOV	DS:HlpSel,AX		; For the way back to the index
		MOV	SI,AX
		ADD	SI,AX
		ADD	SI,AX
		ADD	SI,SI
		MOV	AX,WORD PTR DS:HlpText[SI+2]
		MOV	DS:HlpPos.Lo,AX
		MOV	AX,WORD PTR DS:HlpText[SI+4]
		MOV	DS:HlpPos.Hi,AX
		CALL	HelpRead
HelpLoad3:	RETN

;---------------------------------------------------------------
;	Read entry at HlpPos
;	Return:	   CY - error
;---------------------------------------------------------------
HelpRead:	MOV	BX,DS:HlpHandle
		MOV	DX,DS:HlpPos.Lo
		MOV	CX,DS:HlpPos.Hi
		MOV	AX,4200h
		CALL	Intr21
		JC	HelpRead1
		MOV	CX,26
		MOV	DX,OFFSET HlpText
		CALL	HelpGet
		JC	HelpRead1
		CALL	HelpCode
		MOV	AX,WORD PTR DS:HlpText[4]
		MOV	DS:HlpLins,AX
		MOV	CX,WORD PTR DS:HlpText[2]
		CMP	CX,LenHelp+1
		CMC
		JC	HelpRead1
		CALL	HelpGet
		JC	HelpRead1
		CALL	HelpCode
HelpRead1:	RETN

;---------------------------------------------------------------
;	Read CX bytes to DS:DX
;		   BX - file handle
;	Return:	   CY - error
;---------------------------------------------------------------
HelpGet:	MOV	AH,3Fh
		CALL	Intr21
		JC	HelpGet1
		CMP	AX,CX			; CY if there are less
HelpGet1:	RETN

HelpCode:	PUSH	CX
		MOV	SI,DX
		JCXZ	HelpCode2
HelpCode1:	XOR	BYTE PTR DS:[SI],1Ah
		INC	SI
		LOOP	HelpCode1
HelpCode2:	POP	CX
		CLC
		RETN

;---------------------------------------------------------------
;	Output lines from HlpTop, first correct it and HlpSel
;---------------------------------------------------------------
HelpDraw:	CALL	HelpLines
		MOV	CX,AX
		MOV	DX,DS:HlpLins
		CMP	DS:HlpTopic,0
		JNE	HelpDraw3
		MOV	AX,DS:HlpSel		; Index: the cursor must be seen
		OR	AX,AX
		JNS	HelpDraw1
		XOR	AX,AX
HelpDraw1:	CMP	AX,DX
		JL	HelpDraw2
		MOV	AX,DX
		DEC	AX
HelpDraw2:	MOV	DS:HlpSel,AX
		CMP	AX,DS:HlpTop
		JGE	HelpDraw7
		MOV	DS:HlpTop,AX
HelpDraw7:	SUB	AX,CX
		INC	AX
		CMP	AX,DS:HlpTop
		JLE	HelpDraw3
		MOV	DS:HlpTop,AX
HelpDraw3:	SUB	DX,CX			; The last line at the bottom
		MOV	AX,DS:HlpTop
		CMP	AX,DX
		JLE	HelpDraw4
		MOV	AX,DX
HelpDraw4:	OR	AX,AX
		JNS	HelpDraw5
		XOR	AX,AX
HelpDraw5:	MOV	DS:HlpTop,AX
		PUSH	CX
		MOV	DI,OFFSET HlpText	; First line
		CMP	DS:HlpTopic,0
		JNE	HelpDraw6
		MOV	CX,DS:HlpLins
		ADD	DI,CX
		ADD	DI,CX
		ADD	DI,CX
		ADD	DI,CX
		ADD	DI,CX
		ADD	DI,CX
HelpDraw6:	MOV	DX,AX			; Its number
		MOV	BX,AX
		OR	BX,BX
		JE	HelpDraw9
HelpDraw8:	CALL	StrLen			; Changes AL
		ADD	DI,CX
		DEC	BX
		JNE	HelpDraw8
HelpDraw9:	MOV	SI,DI
		POP	CX
		MOV	BX,DS:HlpBase
		ADD	BX,206h
HelpLine:	MOV	BP,OFFSET Help_P
		CMP	DS:HlpTopic,0
		JNE	HelpLine1
		CMP	DX,DS:HlpSel
		JNE	HelpLine1
		MOV	BP,OFFSET HelpCur_P
HelpLine1:	CALL	HelpClear
		CMP	DX,DS:HlpLins
		JAE	HelpLine2
		PUSH	DX
		MOV	DX,OFFSET HelpErr_T
		MOV	AL,HelpWidth
		CALL	NgLine
		POP	DX
HelpLine2:	INC	BH
		INC	DX
		LOOP	HelpLine
		MOV	BP,OFFSET Help_P	; Keys
		CALL	HelpClear
		INC	BH
		CALL	HelpClear
		MOV	SI,OFFSET HelpKeys1_S
		CMP	DS:HlpTopic,0
		JE	HelpKeys
		MOV	SI,OFFSET HelpKeys2_S
HelpKeys:	MOV	DS,CS:SubsSeg
		ADD	BL,HelpWidth/2
		MOV	DX,OFFSET HelpErr_T
		CALL	CntLine
		PUSH	ES
		POP	DS
		MOV	BX,DS:HlpBase
		MOV	DX,DS:HlpSize
		CALL	Window
		RETN

;---------------------------------------------------------------
;	Clear line
;		BH,BL - coordinates
;		CS:BP - color table of Dgroup
;---------------------------------------------------------------
HelpClear:	PUSH	CX
		PUSH	DS
		MOV	DS,CS:SubsSeg
		MOV	AH,DS:[BP]
		POP	DS
		CALL	Color
		MOV	AL,' '
		MOV	CX,HelpWidth
		PUSH	ES
		CALL	BasAdr
		REP	STOSW
		POP	ES
		POP	CX
		RETN
