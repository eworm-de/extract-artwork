/*
 * (C) 2015-2026 by Christian Hesse <mail@eworm.de>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 */

#include <stdio.h>
#include <stdlib.h>

#include <libavformat/avformat.h>
#ifdef HAVE_MAGIC
#include <magic.h>
#endif /* HAVE_MAGIC */

/* global variables */
char *program = NULL;

int main(int argc, char **argv) {
	unsigned int i, j;
	FILE * album_art;
	char * album_art_file = NULL;
	AVPacket pkt;
	AVFormatContext * pFormatCtx;
#ifdef HAVE_MAGIC
	magic_t magic = NULL;
#endif /* HAVE_MAGIC */

	program = argv[0];

	if (argc < 2) {
		printf("usage: %s file1.mp3 [file2.mp3 ...]\n", program);
		return EXIT_FAILURE;
	}

#ifdef HAVE_MAGIC
	if ((magic = magic_open(MAGIC_MIME_TYPE)) == NULL) {
		fprintf(stderr, "%s: Could not initialize magic library.\n", program);
		goto out40;
	}

	if (magic_load(magic, NULL) != 0) {
		fprintf(stderr, "%s: Could not load magic database: %s\n", program, magic_error(magic));
		magic_close(magic);
		goto out30;
	}
#endif /* HAVE_MAGIC */

	/* libav */
#if LIBAVFORMAT_VERSION_INT < AV_VERSION_INT(58, 9, 100)
	av_register_all();
#endif

	/* only fatal messages from libav */
	av_log_set_level(AV_LOG_FATAL);

	pFormatCtx = avformat_alloc_context();

	for (i = 1; i < argc; i++) {
		const char *file = argv[i];
#ifdef HAVE_MAGIC
		const char *magic_mime;

		if ((magic_mime = magic_file(magic, file)) == NULL) {
			fprintf(stderr, "%s: We did not get a MIME type...\n", program);
			goto next;
		} 

		/* Are there more mime-types supporting embedded artwork? Tell me! */
		if (strcmp(magic_mime, "audio/flac") != 0 &&
		    strcmp(magic_mime, "audio/mp4") != 0 &&
		    strcmp(magic_mime, "audio/mpeg") != 0 &&
		    strcmp(magic_mime, "audio/ogg") != 0 &&
		    strcmp(magic_mime, "audio/x-m4a") != 0 &&
		    strcmp(magic_mime, "video/mp4") != 0) {
			fprintf(stderr, "%s: not a supported media file\n", file);
			goto next;
		}
#endif /* HAVE_MAGIC */

		if (avformat_open_input(&pFormatCtx, file, NULL, NULL) != 0) {
			fprintf(stderr, "%s: failed to open file for reading: %s\n", program, file);
			goto next;
		}

		/* find the first attached picture, if available */
		for (j = 0; j < pFormatCtx->nb_streams; j++) {
			if (pFormatCtx->streams[j]->disposition & AV_DISPOSITION_ATTACHED_PIC) {
				pkt = pFormatCtx->streams[j]->attached_pic;

				album_art_file = malloc(strlen(file) + 9);
				sprintf(album_art_file, "%s.%03u.jpg", file, j);

				printf("%s: found artwork in '%s', writing to file: %s\n", program, file, album_art_file);

				if ((album_art = fopen(album_art_file, "wb")) == NULL)
					fprintf(stderr, "%s: failed to open file for writing: %s\n", program, album_art_file);

				if (fwrite(pkt.data, pkt.size, 1, album_art) != 1)
					fprintf(stderr, "%s: failed to write to file: %s\n", program, album_art_file);

				fclose(album_art);
				free(album_art_file);
			}
		}
next:
		avformat_close_input(&pFormatCtx);
	}
	avformat_free_context(pFormatCtx);

out30:
#ifdef HAVE_MAGIC
	if (magic != NULL)
		magic_close(magic);
out40:
#endif /* HAVE_MAGIC */

	return EXIT_SUCCESS;
}
