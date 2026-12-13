#include "plugin.hpp"
#include "TransferFunction.hpp"
#include <cmath>

static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float sanitizef(float v) { return std::isfinite(v) ? v : 0.f; }
static inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }

struct SGS307 : Module {
	enum ParamId {
		A_SELECTOR, A_INSEL_ATTEN, A_OUT0, A_OUT10, A_BREAK_ON, A_BREAK_IN, A_BREAK_OUT,
		B_SELECTOR, B_INSEL_ATTEN, B_OUT0, B_OUT10, B_BREAK_ON, B_BREAK_IN, B_BREAK_OUT,
		C_SELECTOR, C_INSEL_ATTEN, C_OUT0, C_OUT10, C_BREAK_ON, C_BREAK_IN, C_BREAK_OUT,
		D_SELECTOR, D_INSEL_ATTEN, D_OUT0, D_OUT10, D_BREAK_ON, D_BREAK_IN, D_BREAK_OUT,
		PARAMS_LEN
	};
	enum InputId {
		A_A1, A_A2, A_INSEL,
		B_A1, B_A2, B_INSEL,
		C_A1, C_A2, C_INSEL,
		D_A1, D_A2, D_INSEL,
		INPUTS_LEN
	};
	enum OutputId { A_OUT, B_OUT, C_OUT, D_OUT, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	static int selParam(int ch) { return ch * 7 + 0; }
	static int attenParam(int ch) { return ch * 7 + 1; }
	static int out0Param(int ch) { return ch * 7 + 2; }
	static int out10Param(int ch) { return ch * 7 + 3; }
	static int breakOnParam(int ch) { return ch * 7 + 4; }
	static int breakInParam(int ch) { return ch * 7 + 5; }
	static int breakOutParam(int ch) { return ch * 7 + 6; }
	static int a1Input(int ch) { return ch * 3 + 0; }
	static int a2Input(int ch) { return ch * 3 + 1; }
	static int inselInput(int ch) { return ch * 3 + 2; }

	SGS307() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		const char* letters = "ABCD";
		for (int ch = 0; ch < 4; ch++) {
			std::string p = string::f("Channel %c", letters[ch]);
			configParam(selParam(ch), 0.f, 1.f, 0.5f, p + " selector", "%", 0.f, 100.f);
			configParam(attenParam(ch), -1.f, 1.f, 1.f, p + " in select CV attenuverter", "%", -100.f, 100.f);
			configParam(out0Param(ch), 0.f, 10.f, 0.f, p + " output at 0 volts", " V");
			configParam(out10Param(ch), 0.f, 10.f, 10.f, p + " output at 10 volts", " V");
			configSwitch(breakOnParam(ch), 0.f, 1.f, 0.f, p + " breakpoint", {"Off", "On"});
			paramQuantities[breakOnParam(ch)]->randomizeEnabled = false;
			configParam(breakInParam(ch), 0.f, 10.f, 5.f, p + " breakpoint in", " V");
			configParam(breakOutParam(ch), 0.f, 10.f, 5.f, p + " breakpoint out", " V");

			configInput(a1Input(ch), p + " input A1");
			configInput(a2Input(ch), p + " input A2");
			configInput(inselInput(ch), p + " in select CV input");
			configOutput(ch, p + " output");
		}
	}

	void process(const ProcessArgs& args) override {
		(void)args;
		for (int ch = 0; ch < 4; ch++) {
			float a1 = clampf(sanitizef(inputs[a1Input(ch)].getVoltage()), -10.f, 10.f);
			float a2 = clampf(sanitizef(inputs[a2Input(ch)].getVoltage()), -10.f, 10.f);
			float insel = clampf(sanitizef(inputs[inselInput(ch)].getVoltage()), -10.f, 10.f);
			float selected;
			if (!inputs[a1Input(ch)].isConnected()) {
				selected = insel * a2 / 10.f;
			} else {
				float p = clamp01(sanitizef(params[selParam(ch)].getValue()));
				if (inputs[inselInput(ch)].isConnected()) {
					float att = clampf(sanitizef(params[attenParam(ch)].getValue()), -1.f, 1.f);
					p = clamp01(p + att * insel / 10.f);
				}
				selected = (1.f - p) * a1 + p * a2;
			}
			float out0 = clampf(sanitizef(params[out0Param(ch)].getValue()), 0.f, 10.f);
			float out10 = clampf(sanitizef(params[out10Param(ch)].getValue()), 0.f, 10.f);
			bool brOn = sanitizef(params[breakOnParam(ch)].getValue()) > 0.5f;
			float brIn = clampf(sanitizef(params[breakInParam(ch)].getValue()), 0.f, 10.f);
			float brOut = clampf(sanitizef(params[breakOutParam(ch)].getValue()), 0.f, 10.f);
			outputs[ch].setVoltage(applyTransfer307(selected, out0, out10, brOn, brIn, brOut));
		}
	}
};

struct SGS307Widget : ModuleWidget {
	SGS307Widget(SGS307* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SGS307.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Horizontal channel bands (Chunk 8 redesign): creation order is the
		// locked tab order (per channel) and now matches panel order.
		for (int ch = 0; ch < 4; ch++) {
			float y1 = 52.f + ch * 80.f;
			float y2 = y1 + 40.f;
			addInput(createInputCentered<PJ301MPort>(Vec(38.f, y1), module, SGS307::a1Input(ch)));
			addInput(createInputCentered<PJ301MPort>(Vec(108.f, y1), module, SGS307::a2Input(ch)));
			addParam(createParamCentered<RoundBlackKnob>(Vec(178.f, y1), module, SGS307::selParam(ch)));
			addInput(createInputCentered<PJ301MPort>(Vec(248.f, y1), module, SGS307::inselInput(ch)));
			addParam(createParamCentered<RoundBlackKnob>(Vec(318.f, y1), module, SGS307::attenParam(ch)));
			addParam(createParamCentered<RoundBlackKnob>(Vec(378.f, y1), module, SGS307::out0Param(ch)));
			addParam(createParamCentered<RoundBlackKnob>(Vec(38.f, y2), module, SGS307::out10Param(ch)));
			addParam(createParamCentered<CKSS>(Vec(108.f, y2), module, SGS307::breakOnParam(ch)));
			addParam(createParamCentered<RoundBlackKnob>(Vec(178.f, y2), module, SGS307::breakInParam(ch)));
			addParam(createParamCentered<RoundBlackKnob>(Vec(248.f, y2), module, SGS307::breakOutParam(ch)));
			addOutput(createOutputCentered<PJ301MPort>(Vec(318.f, y2), module, ch));
		}
	}
};

Model* modelSGS307 = createModel<SGS307, SGS307Widget>("SGS307");
