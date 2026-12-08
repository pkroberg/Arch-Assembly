Mov ax 10             ;number of iterations
mov cx 0 			    ;loop counter
mov dx 0 		   	 ;sum
fun [35] 2 30 50      ;function to check if int is in range 30-50
put                   ;loop start
add dx [12]
add cx 1
cmp cx ax
jb [6]
mov ax dx
put
mov [100] ax          ;store result
halt











get
mov bx [34]
cmp ax [bx+1]
jb [35]
mov bx [34]
cmp ax [bx+2]
ja [35]
ret