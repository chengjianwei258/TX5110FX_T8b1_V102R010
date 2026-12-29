
{
	.camId = 0,
	.load_sensor = load_os04l10_sensor_driver,
	.load_actuator = NULL,
	// .load_csi = NULL,
	.load_csi2d = load_os04l10_csi2d_driver,

	.tuning = {
		{load_os04l10_normal_tuning, "os04l10_nor.tun"}, /// mode 0
//		{Load_os04l10_Dol2_Tuning, "os04l10_dol2.tun"}, /// mode 0
	},
	.calibration = {load_os04l10_calibration, "os04l10.cal"},

},

