// Deliberately compile against the game's existing v6b header, not upstream's.
#include <cstdio>
#include <cstdlib>
#include <csetjmp>
#include <cstring>
#define JPEGLIB_USE_STDIO
extern "C" {
#include "jpeglib/jpeglib.h"
}
struct TestError { jpeg_error_mgr base; jmp_buf jump; };
static void FailJPEG( j_common_ptr info )
{
    info->err->output_message( info ); // Exercise real modern CRT diagnostics.
    longjmp( reinterpret_cast<TestError *>( info->err )->jump, 1 );
}
int main()
{
    FILE *file = tmpfile();
    if ( !file ) return 1;
    jpeg_compress_struct writer = {};
    TestError writeError = {};
    writer.err = jpeg_std_error( &writeError.base );
    writer.err->error_exit = FailJPEG;
    if ( setjmp( writeError.jump ) ) { jpeg_destroy_compress( &writer ); fclose( file ); return 2; }
    jpeg_create_compress( &writer );
    jpeg_stdio_dest( &writer, file );
    writer.image_width = 17; writer.image_height = 13;
    writer.input_components = 3; writer.in_color_space = JCS_RGB;
    jpeg_set_defaults( &writer );
    jpeg_set_quality( &writer, 95, TRUE );
    jpeg_start_compress( &writer, TRUE );
    unsigned char row[17 * 3];
    for ( int i = 0; i < 17; ++i ) { row[i*3] = 64; row[i*3+1] = 128; row[i*3+2] = 192; }
    JSAMPROW rows[] = { row };
    while ( writer.next_scanline < writer.image_height ) jpeg_write_scanlines( &writer, rows, 1 );
    jpeg_finish_compress( &writer ); jpeg_destroy_compress( &writer );
    rewind( file );
    jpeg_decompress_struct reader = {};
    TestError readError = {};
    reader.err = jpeg_std_error( &readError.base ); reader.err->error_exit = FailJPEG;
    if ( setjmp( readError.jump ) ) { jpeg_destroy_decompress( &reader ); fclose( file ); return 3; }
    jpeg_create_decompress( &reader ); jpeg_stdio_src( &reader, file );
    if ( jpeg_read_header( &reader, TRUE ) != JPEG_HEADER_OK ) return 4;
    reader.out_color_space = JCS_RGB;
    jpeg_start_decompress( &reader );
    if ( reader.output_width != 17 || reader.output_height != 13 || reader.output_components != 3 ) return 5;
    while ( reader.output_scanline < reader.output_height )
    {
        jpeg_read_scanlines( &reader, rows, 1 );
        for ( int i = 0; i < 17; ++i )
            if ( abs( row[i*3]-64 ) > 3 || abs( row[i*3+1]-128 ) > 3 || abs( row[i*3+2]-192 ) > 3 ) return 6;
    }
    jpeg_finish_decompress( &reader ); jpeg_destroy_decompress( &reader ); fclose( file );
    file = tmpfile(); if ( !file ) return 7;
    fputs( "not a jpeg", file ); rewind( file );
    memset( &reader, 0, sizeof( reader ) );
    reader.err = jpeg_std_error( &readError.base ); reader.err->error_exit = FailJPEG;
    if ( setjmp( readError.jump ) )
    {
        jpeg_destroy_decompress( &reader ); fclose( file );
        puts( "PASS: existing JPEG ABI, encode/decode, stdio and malformed input" );
        return 0;
    }
    jpeg_create_decompress( &reader ); jpeg_stdio_src( &reader, file );
    jpeg_read_header( &reader, TRUE );
    jpeg_destroy_decompress( &reader ); fclose( file );
    return 8; // Malformed input must have reached error_exit.
}
