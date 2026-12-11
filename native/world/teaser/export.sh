#!/bin/zsh
# export.sh MASTER.mkv SOUND.wav: the 1080p file and the 720p one under 10 MB
A=(-map 0:v -map 1:a -map_metadata -1 -map_chapters -1 -fflags +bitexact -flags:v +bitexact -flags:a +bitexact -movflags +faststart -t 22 -bsf:v filter_units=remove_types=6)
C=(-colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv); M=out_color_matrix=bt709:out_range=tv,format=yuv420p; L=$(mktemp -d)/pass
ffmpeg -v error -y -i $1 -i $2 $A -vf scale=$M $C -c:v libx264 -preset slower -crf 15 -profile:v high -level 4.2 -c:a aac -b:a 320k rondo_teaser_1080p.mp4
P=(-vf scale=1280:720:flags=lanczos:$M $C -c:v libx264 -preset veryslow -b:v 3000k -maxrate 8000k -bufsize 8000k -profile:v high -passlogfile $L)
ffmpeg -v error -y -i $1 $P -pass 1 -an -f null /dev/null
ffmpeg -v error -y -i $1 -i $2 $A $P -pass 2 -c:a aac -b:a 160k rondo_teaser_720p.mp4
ls -l *.mp4
