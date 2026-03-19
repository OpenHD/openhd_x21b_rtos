
config_filename = ''

def set(new_filename):
    global config_filename
    config_filename = new_filename

def defined(macro):
    with open(config_filename, 'r') as f:
        for line in f:
            line = line.strip()
            if line.startswith('#define'):
                # 提取#define后的第一个连续字符串
                define_content = line[8:].strip().split(maxsplit=1)[0]
                if define_content == macro:
                    return True
    return False

def depend(type):
    if defined(type):
        return ''
    else:
        return 'APP_TYPE_NOT_DEFINED'