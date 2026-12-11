[BITS 32]

[GLOBAL go_cli]
go_cli:
  cli
  ret

[GLOBAL go_sti]
go_sti:
  sti
  ret

[GLOBAL go_lidt]
go_lidt:
  ; esp + 4 - pointer to the IDT descriptor
  mov eax, dword [esp + 4]
  lidt [eax]
  ret

[GLOBAL endless_loop]
endless_loop:
  jmp endless_loop

; my calling convention:
; edi, esi, ecx - first three arguments
; edi, esi, ecx - must be unchanged by the end of a function
; eax - return value

is_inside:
  ; edi - dst
  ; esi - src
  ; ecx - size

  ; src <= dst && dst < src + size
  cmp esi, edi
  ja .false

  lea eax, [esi + ecx]
  cmp edi, eax
  jb .true



.false:
  xor eax, eax
  jmp .end


.true:
  xor eax, eax
  inc eax

.end:
  ret


[GLOBAL memmove] ; void* memmove(void* dst, const void* src, size_t size)
memmove:
  push ebp
  mov ebp, esp
  push ebx
  push esi
  push edi

  ; ebp + 8 - dst
  ; ebp + 12 - src
  ; ebp + 16 - size

  mov edi, dword [ebp + 8] ; dst
  mov esi, dword [ebp + 12] ; src
  mov ecx, dword [ebp + 16] ; size

  call is_inside
  test eax, eax
  jnz .go_backwards

.go_forwards:
  cld
  rep movsb
  jmp .done

.go_backwards:
  std
  lea esi, [esi + ecx - 1]
  lea edi, [edi + ecx - 1]
  rep movsb

.done:
  cld
  mov eax, dword [ebp + 8] ; return dst

  pop edi
  pop esi
  pop ebx
  pop ebp
  ret

[EXTERN universal_handler]

[GLOBAL collect_context]
collect_context:
  push ds
  push es
  push fs
  push gs
  pusha
  mov ebx, esp
  and esp, -16
  cld
  mov eax, 0x10
  mov ds, eax
  mov es, eax
  mov fs, eax
  mov gs, eax
  push 0
  push 0
  push 0
  push ebx
  call universal_handler
  mov esp, ebx
get_back:
  popa
  pop gs
  pop fs
  pop es
  pop ds
  add esp, 8 ; pop error code and vector number
  iret

[GLOBAL restore]
restore:
  mov esp, dword [esp + 4]
  jmp get_back

; void delay()
[GLOBAL delay]
delay:
  push ebx

  cpuid
  cpuid
  cpuid
  cpuid
  cpuid

  pop ebx
  ret

; void write_to_port(u16 port, u8 value)
[GLOBAL write_to_port]
write_to_port:
  ; esp + 4 - port
  ; esp + 8 - value

  mov dx, word [esp + 4]
  mov al, byte [esp + 8]

  out dx, al
  ret

; u8 read_from_port(u16 port)
[GLOBAL read_from_port]
read_from_port:
  ; esp + 4 - port

  mov dx, word [esp + 4]
  in al, dx
  ret

[GLOBAL get_eflags]
get_eflags:
  pushfd
  pop eax
  ret

[GLOBAL get_esp]
get_esp:
  mov eax, esp
  ret

[GLOBAL print_int_syscall]
print_int_syscall:
  ; esp + 4 - int value
  mov eax, dword [esp + 4]
  int 0x80
  ret

[GLOBAL set_cr4_pse]
set_cr4_pse:
  mov eax, cr4
  or eax, 0x10
  mov cr4, eax
  ret

[GLOBAL set_cr3]
set_cr3:
  ; esp + 4 - page_directory* pd
  mov eax, dword [esp + 4]
  mov cr3, eax
  ret

[GLOBAL turn_on_paging]
turn_on_paging:
  mov eax, cr0
  or eax, 0x80000000
  mov cr0, eax
  ret

[GLOBAL turn_off_paging]
turn_off_paging:
  mov eax, cr0
  and eax, 0x7FFFFFFF
  mov cr0, eax
  ret

[GLOBAL exit]
exit:
  mov eax, dword [esp + 4] ; exit code
  int 0x81
  ret                      ; should never be reached

[GLOBAL get_cr2]
get_cr2:
  mov eax, cr2
  ret

[GLOBAL endless_recursion]
endless_recursion:
  sub esp, 4092
  call endless_recursion
  ret

[GLOBAL n_rec]
n_rec:
  mov eax, dword [esp + 4]
  cmp eax, 0
  jz to_ret
  sub esp, 4088
  dec eax
  push eax
  call n_rec
  add esp, 4092

to_ret:
  ret