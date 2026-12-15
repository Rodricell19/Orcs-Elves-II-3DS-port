from pathlib import Path
from PIL import Image
root=Path(__file__).parent
def bake(file,name,reverse):
    image=Image.open(root/file).convert('RGB')
    values=[]
    for x in range(image.width):
        for y in range(image.height):
            r,g,b=image.getpixel((x,image.height-1-y if reverse else y))
            values.append(str((r>>3)<<11|(g>>2)<<5|b>>3))
    dst='labels.h' if reverse else 'use_es.h'
    (root/dst).write_text('static const unsigned short '+name+'[]={\n'+',\n'.join(','.join(values[i:i+48]) for i in range(0,len(values),48))+'};\n')
bake('panel_ds.png','panel_base',True)
bake('button_es.png','use_es',False)
