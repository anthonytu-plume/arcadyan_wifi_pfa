/*
 * FFT Machine Learning interface
 *
 * $ Copyright Broadcom Corporation $
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 * $Id: $
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
/*
#define TYPEDEF_FLOAT_T
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netdb.h>
#include <errno.h>
#include <pthread.h>
#include <linux/ethtool.h>
#include <linux/sockios.h>
#include <linux/if.h>
#include <errno.h>
*/
#include <iostream>
#include <termios.h>
#include <unistd.h>

#include "kiss_fft.h"
#include "fft_ml.h"

#include "tensorflow/lite/model.h"       // tflite::FlatBufferModel
#include "tensorflow/lite/interpreter.h" // tflite::Interpreter
#include "tensorflow/lite/kernels/register.h" // tflite::ops
#include "bstorm_delegate.h"             // bstorm_TfLiteDelegate

class ML {
private:
	ml_model_spec_t spec;
	tflite::ops::builtin::BuiltinOpResolver resolver;
	std::unique_ptr<tflite::FlatBufferModel> model;
	std::unique_ptr<tflite::Interpreter> interpreter;

	bstorm_TfLiteDelegate* bstorm_delegate;
	struct bstorm_DelegateConfig bstm_delegate_config;
	TfLiteDelegate* delegate;

	ml_tensor_dim_t input_dimensions;
	ml_tensor_dim_t output_dimensions;

	void *ml_tensor_input_data(int index, ml_model_quant quant);
	bool tensor_size_okay(ml_tensor_dim_t *a, ml_tensor_dim_t *b);
	bool tensor_size_check(ml_tensor_t *in, ml_tensor_t *out);
	void *tflite_input_data(int index);
	void *tflite_output_data(int index);
public:
	ML(ml_model_spec_t *spec);
	~ML();
	int init();
	void print_model_info();
	int infer(ml_tensor_t *in, ml_tensor_t *out);

};

ML::ML(ml_model_spec_t *spec_in)
{
	spec = *spec_in;
	bzero(&input_dimensions, sizeof(input_dimensions));
	bzero(&output_dimensions, sizeof(output_dimensions));
	bstm_delegate_config = { 0 };
	delegate = nullptr;
}

int ML::init()
{
	if (spec.input_dimensions.rank > ML_MAX_TENSOR_RANK) {
		printf("error: %s: input rank %d > %d\n",
			__FUNCTION__, spec.input_dimensions.rank, ML_MAX_TENSOR_RANK);
		return -1;
	}

	input_dimensions = spec.input_dimensions;

	if (spec.output_dimensions.rank > ML_MAX_TENSOR_RANK) {
		printf("error: %s: output rank %d > %d\n",
			__FUNCTION__, spec.output_dimensions.rank, ML_MAX_TENSOR_RANK);
		return -1;
	}

	output_dimensions = spec.output_dimensions;

	if (spec.accelerate) {
		bstorm_DelegateConfig_Init(&bstm_delegate_config);

		// Set debug level to message so we can see when BSTM drivers are used
		bstm_delegate_config.debug_level = bstorm_delegate_debug_level_message;

		bstorm_delegate = bstorm_TfLiteDelegate_Create(&bstm_delegate_config);

		if (!bstorm_delegate)
		{
			printf("error: %s: bstorm_TfLiteDelegate_Create() failed!\n", __FUNCTION__);
			return -1;
		}

		delegate = bstorm_TfLiteDelegate_GetDelegate(bstorm_delegate);

		if (!delegate)
		{
			printf("error: %s: bstorm_TfLiteDelegate_GetDelegate() failed!\n", __FUNCTION__);
			return -1;
		}
	}

	// Load model
	model = tflite::FlatBufferModel::BuildFromFile(spec.filename);

	if (model == nullptr) {
		printf("error: %s: Loading file %s failed!\n", __FUNCTION__, spec.filename);
		return -1;
	}

	// Build the interpreter with the InterpreterBuilder.
	// Note: all Interpreters should be built with the InterpreterBuilder,
	// which allocates memory for the Interpreter and does various set up
	// tasks so that the Interpreter can read the provided model.

	tflite::InterpreterBuilder builder(*model, resolver);

	builder(&interpreter);

	if (interpreter == nullptr) {
		printf("error: %s: Loading file %s failed!\n", __FUNCTION__, spec.filename);
		return -1;
	}

	if (spec.accelerate) {
		// Modify the interpreter with the BStorm delegate
		if (interpreter->ModifyGraphWithDelegate(delegate) != kTfLiteOk)
		{
			printf("error: %s: ModifyGraphyWithDelegate failed for %s!\n", __FUNCTION__,
				spec.filename);
			return -1;
		}
	}

	// Allocate tensor buffers.
	if (interpreter->AllocateTensors() != kTfLiteOk) {
		printf("error: %s: AllocateTensors failed for %s!\n", __FUNCTION__,
			spec.filename);
		return -1;
	}

	print_model_info();
	return 0;
}

void ML::print_model_info()
{
	// Print model input info
	printf("=== TFLite Model Info ===\n");
	printf("Inputs:\n");
	for (int i = 0; i < interpreter->inputs().size(); ++i) {
		int idx = interpreter->inputs()[i];
		TfLiteTensor* tensor = interpreter->tensor(idx);
		printf("  Input %d: name=%s, type=%d, shape=[",
			i, tensor->name, TfLiteTypeGetName(tensor->type));
		for (int d = 0; d < tensor->dims->size; ++d) {
			printf("%d", tensor->dims->data[d]);
			if (d < tensor->dims->size - 1) {
				printf(", ");
			}
		}
		printf("]\n");
	}

	// Print model output info
	printf("Outputs:\n");
	for (int i = 0; i < interpreter->outputs().size(); ++i) {
		int idx = interpreter->outputs()[i];
		TfLiteTensor* tensor = interpreter->tensor(idx);

		printf("  Output %d: name=%s, type=%d, shape=[",
			i, tensor->name, TfLiteTypeGetName(tensor->type));

		for (int d = 0; d < tensor->dims->size; ++d) {
			printf("%d", tensor->dims->data[d]);
			if (d < tensor->dims->size - 1) {
				printf(", ");
			}
		}
		printf("]\n");
	}

	// Estimate number of parameters (very basic sum of all tensor elements)
	size_t total_params = 0;
	for (int i = 0; i < interpreter->tensors_size(); ++i) {
		TfLiteTensor* tensor = interpreter->tensor(i);
		if (tensor->allocation_type == kTfLiteMmapRo) {
			size_t param_count = 1;
			for (int j = 0; j < tensor->dims->size; ++j) {
				param_count *= tensor->dims->data[j];
			}
			total_params += param_count;
		}
	}
	printf("\nApprox. total read-only parameters: %d\n", total_params);

}

ML::~ML()
{
	if (bstorm_delegate)
	{
		// Deinitialize BStorm delegate
		bstorm_TfLiteDelegate_Destroy(bstorm_delegate);

		bstorm_delegate = NULL;
	}
}
/* Check that in/out tensors match the model expectation */
bool ML::tensor_size_okay(ml_tensor_dim_t *a, ml_tensor_dim_t *b)
{
	bool ok;
	int k;

	ok = a->quant == b->quant;
	ok &= a->byte_count == b->byte_count;
	ok &= a->rank == b->rank;
	for (k = 0; k < a->rank; k++) {
		ok &= a->dimensions[k] == b->dimensions[k];
	}

	return ok;
}

/* Check that in/out tensors match the model expectation */
bool ML::tensor_size_check(ml_tensor_t *in, ml_tensor_t *out)
{
	bool ok;

	ok = tensor_size_okay(&input_dimensions, &in->dimensions);
	ok &= tensor_size_okay(&output_dimensions, &out->dimensions);

	return ok;
}

void *ML::tflite_input_data(int index)
{
	switch (input_dimensions.quant) {
	case QUANT_FLOAT32:
		return static_cast<void*>(interpreter->typed_input_tensor<float>(index));
	case QUANT_UINT32:
		return static_cast<void*>(interpreter->typed_input_tensor<int>(index));
	case QUANT_UINT8:
		return static_cast<void*>(interpreter->typed_input_tensor<uint8_t>(index));
	default:
		printf("%s: unsupported quantization %d\n", __FUNCTION__,
			input_dimensions.quant);
		return nullptr;
	}
}

void *ML::tflite_output_data(int index) {

	switch (output_dimensions.quant) {
	case QUANT_FLOAT32:
		return static_cast<void*>(interpreter->typed_output_tensor<float>(index));
	case QUANT_UINT32:
		return static_cast<void*>(interpreter->typed_output_tensor<int>(index));
	case QUANT_UINT8:
		return static_cast<void*>(interpreter->typed_output_tensor<uint8_t>(index));
	default:
		printf("%s: unsupported quantization %d\n", __FUNCTION__,
			output_dimensions.quant);
		return nullptr;
	}
}

int ML::infer(ml_tensor_t *in, ml_tensor_t *out)
{
	void *input_data;
	void *output_data;
	int status;

	// Ensure ml has been initialized
	if (interpreter == nullptr)
	{
		printf("error: %s: uninitialized!\n", __FUNCTION__);
		return -1;
	}

	if (!tensor_size_check(in, out)) {
		printf("error: %s: tensor size mismatch\n", __FUNCTION__);
		return -1;
	}

	// Fill input buffers
	input_data = tflite_input_data(0);

	/* Confirm the copy is in the right format */
	memcpy(input_data, in->data, input_dimensions.byte_count);

	// Run inference
	if ((status = interpreter->Invoke()) != kTfLiteOk)
	{
		printf("error: %s: interpreter invoke failed: code %d\n", status);
		return -1;
	}

	// Read output buffers
	output_data = tflite_output_data(0);
	if (!output_data)
	{
		printf("error: %s: output from inference null\n", __FUNCTION__);
		return -1;
	}

	memcpy(out->data, output_data, out->dimensions.byte_count);

	return 0;
}

/* API to be used by C code */
extern "C" {

void ml_print_model_info(void *_ml)
{
	ML *ml = static_cast<ML*>(_ml);
	ml->print_model_info();
}

void *ml_init(ml_model_spec_t *spec)
{
	ML *ml = new ML(spec);
	int ok;

	ok = ml->init();

	if (ok == 0) {
		return ml;
	} else {
		return nullptr;
	}
}

void ml_deinit(void *_ml)
{
	ML *ml = static_cast<ML*>(_ml);
	ml->~ML();
}

int ml_infer(void *_ml, ml_tensor_t *in, ml_tensor_t *out)
{
	ML *ml = static_cast<ML*>(_ml);
	return ml->infer(in, out);
}

} // extern C
