import pyperclip #剪贴板操作模块 pip install pyperclip
import time #延时模块
import os

while True:
    in_hex = input("0xFF转FF文本替换 Ver 1.0.0\n输入类似0xFF的16进制并回车，程序会自动提取并复制到你的剪贴板（输入q退出）： ")
    out_hex = in_hex.replace('0x','')  # 替换0x
    remove_comma = out_hex.replace(',','')  #替换,号

    if in_hex == "q":
        break
    else:
        clipboard = f'{remove_comma}\n'     # 将输出的文本赋值给变量clipboard
        print(f'\n {clipboard}')
        pyperclip.copy(clipboard)     # 调用pyperclip，将文本复制到剪贴板
        print("已复制到剪贴板~\n")
        time.sleep(3)
        os.system('cls')
#0xAA, 0x03, 0x00, 0xAD, 