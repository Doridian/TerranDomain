// Libjpeg.h: what GESurface uses of libjpeg 6b, which is linked into lle (docs/ENGINE.md; make
// libs-check). The names and the order of the fields are the library's interface, as its jconfig.vc
// has it: a boolean is a byte. The port uses libjpeg's own header.
#ifndef LLE_LIBJPEG_H
#define LLE_LIBJPEG_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <stdio.h>

#ifdef PORT
#if __has_include(<jpeglib.h>)      // the build has it; tools/portcheck.py does without
#include <jpeglib.h>
#define HAS_JPEGLIB
#endif
#endif
#ifndef HAS_JPEGLIB

#define JPEG_LIB_VERSION 62
#define JPOOL_IMAGE 1

typedef unsigned char boolean;
typedef unsigned char JSAMPLE;
typedef JSAMPLE *JSAMPROW;
typedef JSAMPROW *JSAMPARRAY;
typedef U32 JDIMENSION;

typedef enum { JCS_UNKNOWN, JCS_GRAYSCALE, JCS_RGB, JCS_YCbCr, JCS_CMYK, JCS_YCCK } J_COLOR_SPACE;
typedef enum { JDCT_ISLOW, JDCT_IFAST, JDCT_FLOAT } J_DCT_METHOD;
typedef enum { JDITHER_NONE, JDITHER_ORDERED, JDITHER_FS } J_DITHER_MODE;

struct jpeg_common_struct;
struct jpeg_compress_struct;
struct jpeg_decompress_struct;
typedef jpeg_common_struct *j_common_ptr;
typedef jpeg_compress_struct *j_compress_ptr;
typedef jpeg_decompress_struct *j_decompress_ptr;

// the library's own
struct JHUFF_TBL;
struct JQUANT_TBL;
struct jpeg_c_coef_controller;
struct jpeg_c_main_controller;
struct jpeg_c_prep_controller;
struct jpeg_color_converter;
struct jpeg_color_deconverter;
struct jpeg_color_quantizer;
struct jpeg_comp_master;
struct jpeg_component_info;
struct jpeg_d_coef_controller;
struct jpeg_d_main_controller;
struct jpeg_d_post_controller;
struct jpeg_decomp_master;
struct jpeg_destination_mgr;
struct jpeg_downsampler;
struct jpeg_entropy_decoder;
struct jpeg_entropy_encoder;
struct jpeg_forward_dct;
struct jpeg_input_controller;
struct jpeg_inverse_dct;
struct jpeg_marker_reader;
struct jpeg_marker_struct;
struct jpeg_marker_writer;
struct jpeg_progress_mgr;
struct jpeg_scan_info;
struct jpeg_source_mgr;
struct jpeg_upsampler;

struct jpeg_error_mgr {
    void (*error_exit)(j_common_ptr info);
    void (*emit_message)(j_common_ptr info, S32 level);
    void (*output_message)(j_common_ptr info);
    void (*format_message)(j_common_ptr info, char *buffer);
    void (*reset_error_mgr)(j_common_ptr info);
    S32 msg_code;
    union {
        S32 i[8];
        char s[80];
    } msg_parm;
    S32 trace_level;
    S32 num_warnings;
    const char *const *jpeg_message_table;
    S32 last_jpeg_message;
    const char *const *addon_message_table;
    S32 first_addon_message;
    S32 last_addon_message;
};

ASSERT_SIZE(jpeg_error_mgr, 0x84);

// the first of its functions
struct jpeg_memory_mgr {
    void *(*alloc_small)(j_common_ptr info, S32 pool, U32 size);
    void *(*alloc_large)(j_common_ptr info, S32 pool, U32 size);
    JSAMPARRAY (*alloc_sarray)(j_common_ptr info, S32 pool, JDIMENSION samplesPerRow, JDIMENSION rows);
};

#define JPEG_COMMON_FIELDS \
    jpeg_error_mgr *err; \
    jpeg_memory_mgr *mem; \
    jpeg_progress_mgr *progress; \
    void *client_data; \
    boolean is_decompressor; \
    S32 global_state

struct jpeg_common_struct {
    JPEG_COMMON_FIELDS;
};

struct jpeg_compress_struct {
    JPEG_COMMON_FIELDS;
    jpeg_destination_mgr *dest;
    JDIMENSION image_width;
    JDIMENSION image_height;
    S32 input_components;
    J_COLOR_SPACE in_color_space;
    double input_gamma;
    S32 data_precision;
    S32 num_components;
    J_COLOR_SPACE jpeg_color_space;
    jpeg_component_info *comp_info;
    JQUANT_TBL *quant_tbl_ptrs[4];
    JHUFF_TBL *dc_huff_tbl_ptrs[4];
    JHUFF_TBL *ac_huff_tbl_ptrs[4];
    unsigned char arith_dc_L[16];
    unsigned char arith_dc_U[16];
    unsigned char arith_ac_K[16];
    S32 num_scans;
    const jpeg_scan_info *scan_info;
    boolean raw_data_in;
    boolean arith_code;
    boolean optimize_coding;
    boolean CCIR601_sampling;
    S32 smoothing_factor;
    J_DCT_METHOD dct_method;
    U32 restart_interval;
    S32 restart_in_rows;
    boolean write_JFIF_header;
    unsigned char JFIF_major_version;
    unsigned char JFIF_minor_version;
    unsigned char density_unit;
    unsigned short X_density;
    unsigned short Y_density;
    boolean write_Adobe_marker;
    JDIMENSION next_scanline;
    boolean progressive_mode;
    S32 max_h_samp_factor;
    S32 max_v_samp_factor;
    JDIMENSION total_iMCU_rows;
    S32 comps_in_scan;
    jpeg_component_info *cur_comp_info[4];
    JDIMENSION MCUs_per_row;
    JDIMENSION MCU_rows_in_scan;
    S32 blocks_in_MCU;
    S32 MCU_membership[10];
    S32 Ss;
    S32 Se;
    S32 Ah;
    S32 Al;
    jpeg_comp_master *master;
    jpeg_c_main_controller *main;
    jpeg_c_prep_controller *prep;
    jpeg_c_coef_controller *coef;
    jpeg_marker_writer *marker;
    jpeg_color_converter *cconvert;
    jpeg_downsampler *downsample;
    jpeg_forward_dct *fdct;
    jpeg_entropy_encoder *entropy;
    jpeg_scan_info *script_space;
    S32 script_space_size;
};

ASSERT_SIZE(jpeg_compress_struct, 0x168);

struct jpeg_decompress_struct {
    JPEG_COMMON_FIELDS;
    jpeg_source_mgr *src;
    JDIMENSION image_width;
    JDIMENSION image_height;
    S32 num_components;
    J_COLOR_SPACE jpeg_color_space;
    J_COLOR_SPACE out_color_space;
    U32 scale_num;
    U32 scale_denom;
    double output_gamma;
    boolean buffered_image;
    boolean raw_data_out;
    J_DCT_METHOD dct_method;
    boolean do_fancy_upsampling;
    boolean do_block_smoothing;
    boolean quantize_colors;
    J_DITHER_MODE dither_mode;
    boolean two_pass_quantize;
    S32 desired_number_of_colors;
    boolean enable_1pass_quant;
    boolean enable_external_quant;
    boolean enable_2pass_quant;
    JDIMENSION output_width;
    JDIMENSION output_height;
    S32 out_color_components;
    S32 output_components;
    S32 rec_outbuf_height;
    S32 actual_number_of_colors;
    JSAMPARRAY colormap;
    JDIMENSION output_scanline;
    S32 input_scan_number;
    JDIMENSION input_iMCU_row;
    S32 output_scan_number;
    JDIMENSION output_iMCU_row;
    S32 (*coef_bits)[64];
    JQUANT_TBL *quant_tbl_ptrs[4];
    JHUFF_TBL *dc_huff_tbl_ptrs[4];
    JHUFF_TBL *ac_huff_tbl_ptrs[4];
    S32 data_precision;
    jpeg_component_info *comp_info;
    boolean progressive_mode;
    boolean arith_code;
    unsigned char arith_dc_L[16];
    unsigned char arith_dc_U[16];
    unsigned char arith_ac_K[16];
    U32 restart_interval;
    boolean saw_JFIF_marker;
    unsigned char JFIF_major_version;
    unsigned char JFIF_minor_version;
    unsigned char density_unit;
    unsigned short X_density;
    unsigned short Y_density;
    boolean saw_Adobe_marker;
    unsigned char Adobe_transform;
    boolean CCIR601_sampling;
    jpeg_marker_struct *marker_list;
    S32 max_h_samp_factor;
    S32 max_v_samp_factor;
    S32 min_DCT_scaled_size;
    JDIMENSION total_iMCU_rows;
    JSAMPLE *sample_range_limit;
    S32 comps_in_scan;
    jpeg_component_info *cur_comp_info[4];
    JDIMENSION MCUs_per_row;
    JDIMENSION MCU_rows_in_scan;
    S32 blocks_in_MCU;
    S32 MCU_membership[10];
    S32 Ss;
    S32 Se;
    S32 Ah;
    S32 Al;
    S32 unread_marker;
    jpeg_decomp_master *master;
    jpeg_d_main_controller *main;
    jpeg_d_coef_controller *coef;
    jpeg_d_post_controller *post;
    jpeg_input_controller *inputctl;
    jpeg_marker_reader *marker;
    jpeg_entropy_decoder *entropy;
    jpeg_inverse_dct *idct;
    jpeg_upsampler *upsample;
    jpeg_color_deconverter *cconvert;
    jpeg_color_quantizer *cquantize;
};

ASSERT_SIZE(jpeg_decompress_struct, 0x1b0);

extern "C" {
jpeg_error_mgr *jpeg_std_error(jpeg_error_mgr *errors);

void jpeg_CreateCompress(j_compress_ptr info, S32 version, U32 size);
void jpeg_stdio_dest(j_compress_ptr info, FILE *stream);
void jpeg_set_defaults(j_compress_ptr info);
void jpeg_set_quality(j_compress_ptr info, S32 quality, boolean forceBaseline);
void jpeg_start_compress(j_compress_ptr info, boolean writeAllTables);
JDIMENSION jpeg_write_scanlines(j_compress_ptr info, JSAMPARRAY rows, JDIMENSION count);
void jpeg_finish_compress(j_compress_ptr info);
void jpeg_destroy_compress(j_compress_ptr info);

void jpeg_CreateDecompress(j_decompress_ptr info, S32 version, U32 size);
void jpeg_stdio_src(j_decompress_ptr info, FILE *stream);
S32 jpeg_read_header(j_decompress_ptr info, boolean requireImage);
boolean jpeg_start_decompress(j_decompress_ptr info);
JDIMENSION jpeg_read_scanlines(j_decompress_ptr info, JSAMPARRAY rows, JDIMENSION count);
boolean jpeg_finish_decompress(j_decompress_ptr info);
void jpeg_destroy_decompress(j_decompress_ptr info);
}

#define jpeg_create_compress(info) jpeg_CreateCompress((info), JPEG_LIB_VERSION, sizeof(jpeg_compress_struct))
#define jpeg_create_decompress(info) jpeg_CreateDecompress((info), JPEG_LIB_VERSION, sizeof(jpeg_decompress_struct))

#endif

#endif
