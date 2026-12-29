; The speaker's interrupt, in main memory.
;
; CTC channel 0 times each change of the speaker, so a sound goes on while the
; program draws. A tick is 16 T-states of 28 MHz, the CTC's own. The waits come
; from a ring of 256 entries, 256 low bytes at the page _wait_page and then 256
; high ones. After each wait the speaker changes. When the ring is empty the
; CTC stops.

SECTION code_user

PUBLIC _wait_isr
PUBLIC _wait_start
PUBLIC _wait_in
PUBLIC _wait_out
PUBLIC _wait_busy
PUBLIC _wait_page
PUBLIC _wait_room

defc CTC0 = 0x183B
defc RUN = 0x87                 ; interrupt, timer / 16, reset, a constant follows
defc RUN_SLOW = 0xA7            ; the same with / 256: 16 ticks
defc EDGE_TICKS = 34            ; from the end of a wait to the start of the next one
defc NEXT_TICKS = 26            ; the same without an interrupt between them
defc LEAST = 40                 ; the shortest wait for the CTC
defc STOP_TICKS = 4             ; what it takes to stop the CTC
defc REST_TICKS = 16            ; the same when the speaker does not change

_wait_isr:
    push af
    push hl
    ld hl,(left)
    ld a,h
    or l
    jp nz,more
    ld a,(level)
    xor 0x10
    ld (level),a
    out (0xFE),a
    ld a,EDGE_TICKS
    ld (edge),a
next:
    ld a,(_wait_out)
    ld hl,_wait_in
    cp (hl)
    jp z,stop
    ld l,a
    inc a
    ld (_wait_out),a
    ld a,(_wait_page)
    ld h,a
    ld a,(hl)
    inc h
    ld h,(hl)
    ld l,a
    ld a,(edge)
    jp less

more:
    ld a,REST_TICKS
less:                           ; hl = hl - a
    neg
    add a,l
    ld l,a
    jr c,enough
    dec h
    bit 7,h
    jr nz,now                   ; it is over already
enough:
    ld a,h
    or a
    jr nz,run
    ld a,l
    cp LEAST
    jr nc,run
    ; Too short for the CTC: its next interrupt would come before this one is over,
    ; and count for the wait after it. It still runs with the last wait, so stop it
    ; here for the same reason.
    push bc
    ld bc,CTC0
    ld l,a
    ld a,0x03
    out (c),a
    ld a,l
    pop bc
    sub STOP_TICKS
    jr z,now
    jr c,now
spin:
    dec a
    jr nz,spin
now:
    ld hl,0
    ld (left),hl
    ld a,(level)
    xor 0x10
    ld (level),a
    out (0xFE),a
    ld a,NEXT_TICKS
    ld (edge),a
    jp next

run:                            ; hl = ticks to wait
    push bc
    ld bc,CTC0
    ld a,h
    cp 2
    jr c,short
    dec h                       ; steps of 16 ticks, and 256 or more for later
    ld a,h
    cp 0x10
    jr c,middle
    add hl,0x10000 - 0x0EF0     ; 4080 of them now
    ld (left),hl
    ld h,255
    jr slow_run
middle:
    ld a,l
    and 0x0F
    ld (left),a
    ld a,1
    ld (left + 1),a
    ld a,l
    and 0xF0
    or h
    swapnib
    ld h,a
slow_run:
    ld a,RUN_SLOW
    out (c),a
    out (c),h
    jp done
short:
    or a
    jr z,last
    ld a,l                      ; 256 to 511: 128 now
    add a,128
    ld l,a
    jr c,short_left
    dec h
short_left:
    ld (left),hl
    ld h,128
    jr fast
last:
    ld a,l
    ld h,a
    xor a
    ld (left),a
    ld (left + 1),a
fast:
    ld a,RUN
    out (c),a
    out (c),h
done:
    pop bc
    pop hl
    pop af
    ei
    reti

stop:
    push bc
    ld bc,CTC0
    ld a,0x03
    out (c),a
    xor a
    ld (_wait_busy),a
    ld (level),a
    out (0xFE),a
    jp done

; Starts the CTC. It changes AF and BC.
_wait_start:
    di
    ld a,1
    ld (_wait_busy),a
    ld a,0x10
    ld (level),a                ; the first interrupt only takes the first wait
    ld bc,CTC0
    ld a,RUN
    out (c),a
    ld a,64                     ; longer than its interrupt takes
    out (c),a
    ei
    ret

SECTION bss_user

_wait_in:   defs 1
_wait_out:  defs 1
_wait_busy: defs 1
left:       defs 2              ; ticks of this wait that the CTC does not have yet
level:      defs 1
edge:       defs 1              ; EDGE_TICKS or NEXT_TICKS

_wait_page: defs 1
_wait_room: defs 767            ; the ring is on the first multiple of 256 in it
