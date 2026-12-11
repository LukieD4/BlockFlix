# COM5013-Algorithms-and-Data-Structures-CW1

## Contents

- [Guide: Running C++](#guideruncp)
- [Overview](#Overview)
- [Features](#Features)


###### Guide: Running C++
# Windows 11  
### 1 (QT)
You will need to install QT6, preferably  `qt-online-installer-windows-x64-4.11.0.exe` which can be found at https://doc.qt.io/qt-6/qt-online-installation.html, then https://my.qt.io/download (account required).
![alt text](guide/image.png)  

### 2
Continue to follow the QT installation process by ticking the two boxes displayed below.
![alt text](guide/image-1.png)

### 3
The default configuration should look like this `C:\Qt`.
![alt text](guide/image-2.png)

### 4
Continue by acknowledging their TOS.
![alt text](guide/image-3.png)

### 5
All of what is displayed should be a part of your installation.
![alt text](guide/image-4.png)

### 6 (CMake)
Navigate to the install of CMake, download preferably `cmake-4.5.1-windows-x86_64` from https://cmake.org/download/.
![alt text](guide/image-14.png)
![alt text](guide/image-15.png)

### 7 (Visual Studio Code)
Navigate to the install of VSCode, download preferably `VSCodeUserSetup-x64-1.147.0.exe` from https://code.visualstudio.com/download.  
![alt text](guide/image-16.png)

### 7a
You will have to download the extension from the VSC app, or https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools.
![alt text](guide/image-6.png)

### 7b
You will have to download the extension from the VSC app, or https://marketplace.visualstudio.com/items?itemName=ms-vscode.cmake-tools.  

**IF PROMPTED TO SELECT A KIT, PRESS `ESCAPE`** and close the sub-window. We'll come back to this.  

![alt text](guide/image-7.png)


### 8 (GitHub Source)
Clone the BlockFlix repository `https://github.com/LukieD4/BlockFlix.git` which can be found at https://github.com/LukieD4/BlockFlix.  

**CONFIRM** that your current working directory is as follows. etc. **DO NOT** open VSC as "BlockFlix-main/BlockFlix-main/..."
![alt text](guide/image-9.png)

Upon completion, open the `BlockFlix` folder via Visual Studio Code (or you can do it as "Open Folder" in the app itself).  
![alt text](guide/image-5.png)



### 9 (CMake Setup)
Select and open the Visual Studio Code search bar, type "`>cmake: select a kit`", and follow along.
![alt text](guide/image-8.png)
![alt text](guide/image-10.png)
![alt text](guide/image-11.png)

# **Why?**
For some reason `mingw` just fails to be recognised by the system and thus `recursive` is the only option that identifies the tool.   
#
### 9a
Once the search job has completed, summon the search bar again and type "`>cmake: select a kit`" and select `GCC 13.1.0 x86_64-w64-mingw32 Using compilers: C = c:\Qt\Tools\mingw1310_64\bin\gcc.exe`
![alt text](guide/image-12.png)

### 10
**The build will fail, that's okay**, in your `BlockFlix-main/.vscode/settings.json` (you may need to create it yourself), add another entry ensuring you **add a comma after Line 2**, and type the following
```
"cmake.configureArgs": ["-DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64"]
```
![alt text](guide/image-18.png)

### 10a
Navigate to the CMake Button in the side panel and hit **Delete Cache and Reconfigure**.
![alt text](guide/image-17.png)

### 10b
You can finally run and compile the C++ application via the `run (Utility)` by pressing `Build`. 
![alt text](guide/image-19.png)


## Overview
A light-weight movie catalogue for browsing records from either 10k, 70k, 500k or 1m csv entries.  

The application will allow you to add your own records however modified csvs will not persist once the session closes- this is due to thorough experiments and I did not want the original csv being overwritten.

## Features
- Create, Read, Update, Destroy (CRUD)
- Browsing via the search bar using generic substring recognition
- Preview ratings and titles
- Edit entries from within the catalogue
- Change between different seaarching algorithms (Developer bool only; see `main.cpp`)
