mov bx 0
mov cx 10

get
add bx ax
mov dx 1
add cx dx
cmp cx 10
jne [5]

mov [50] bx
mov ax bx
put
halt