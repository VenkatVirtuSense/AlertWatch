g++ -isystem /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include -isystem /home/ubuntu/VirtuSense/json-develop/include -isystem /usr/include/c++/7 -isystem /usr/include -isystem /home/ubuntu/VirtuSense/alert_dependencies/OpenNI-Linux-Arm-2.3/Include -O3 -pedantic -Wall -Wextra -fmessage-length=0 -Wstrict-aliasing=2 -pthread -std=c++1z -c -o amal1.o ../src/amal1.cpp
In file included from ../src/amal1.cpp:1:0:
../src/CVS_Utils.cpp: In static member function â€˜static Point2D CVS_Utils::MapCameraPointToDepthSpace(Point3D, const openni::VideoStream&)â€™:
../src/CVS_Utils.cpp:2814:55: warning: unused parameter â€˜p3dâ€™ [-Wunused-parameter]
 Point2D CVS_Utils::MapCameraPointToDepthSpace(Point3D p3d, const openni::VideoStream& videoStream)
                                                       ^~~
../src/CVS_Utils.cpp:2814:87: warning: unused parameter â€˜videoStreamâ€™ [-Wunused-parameter]
 Point2D CVS_Utils::MapCameraPointToDepthSpace(Point3D p3d, const openni::VideoStream& videoStream)
                                                                                       ^~~~~~~~~~~
In file included from ../src/amal1.cpp:11:0:
../src/CVS_Frame_Diff_Detector.cpp: In member function â€˜cv::Mat CVS_Frame_Diff_Detector::GetDiffMask()â€™:
../src/CVS_Frame_Diff_Detector.cpp:38:116: warning: suggest parentheses around comparison in operand of â€˜|â€™ [-Wparentheses]
  Mat mask_diff = ((frame_queue.front() - frame_queue.back()  > diffTH) | frame_queue.back() - frame_queue.front()  > diffTH) & (frame_queue.front() > 0) & (frame_queue.back() > 0);
                                                                          ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~
In file included from ../src/CVS_AlertCurl_Uploader.h:14:0,
                 from ../src/CVS_AlertCurl_Uploader.cpp:1,
                 from ../src/amal1.cpp:4:
../src/rapidxml_print.hpp: In instantiation of â€˜OutIt rapidxml::internal::print_attributes(OutIt, const rapidxml::xml_node<Ch>*, int) [with OutIt = std::ostream_iterator<char, char, std::char_traits<char> >; Ch = char]â€™:
../src/rapidxml_print.hpp:278:35:   required from â€˜OutIt rapidxml::internal::print_element_node(OutIt, const rapidxml::xml_node<Ch>*, int, int) [with OutIt = std::ostream_iterator<char, char, std::char_traits<char> >; Ch = char]â€™
../src/rapidxml_print.hpp:147:41:   required from â€˜OutIt rapidxml::internal::print_node(OutIt, const rapidxml::xml_node<Ch>*, int, int) [with OutIt = std::ostream_iterator<char, char, std::char_traits<char> >; Ch = char]â€™
../src/rapidxml_print.hpp:417:36:   required from â€˜OutIt rapidxml::print(OutIt, const rapidxml::xml_node<Ch>&, int) [with OutIt = std::ostream_iterator<char, char, std::char_traits<char> >; Ch = char]â€™
../src/rapidxml_print.hpp:430:14:   required from â€˜std::basic_ostream<Ch>& rapidxml::print(std::basic_ostream<Ch>&, const rapidxml::xml_node<Ch>&, int) [with Ch = char]â€™
../src/rapidxml_print.hpp:441:21:   required from â€˜std::basic_ostream<Ch>& rapidxml::operator<<(std::basic_ostream<Ch>&, const rapidxml::xml_node<Ch>&) [with Ch = char]â€™
../src/CVS_EventJson.cpp:73:23:   required from here
../src/rapidxml_print.hpp:205:80: warning: unused parameter â€˜flagsâ€™ [-Wunused-parameter]
         inline OutIt print_attributes(OutIt out, const xml_node<Ch> *node, int flags)
                                                                                ^~~~~
In file included from ../src/amal1.cpp:1:0:
../src/CVS_Utils.cpp: In static member function â€˜static Point2D CVS_Utils::MapCameraPointToDepthSpace(Point3D, const openni::VideoStream&)â€™:
../src/CVS_Utils.cpp:2818:33: warning: â€˜pDepthXâ€™ is used uninitialized in this function [-Wuninitialized]
  return Point2D(pDepthX, pDepthY);
                                 ^
../src/CVS_Utils.cpp:2818:33: warning: â€˜pDepthYâ€™ is used uninitialized in this function [-Wuninitialized]
In file included from /usr/include/c++/7/vector:64:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/types.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:58,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_struct.h:5,
                 from ../src/CVS_Utils.h:14,
                 from ../src/CVS_Utils.cpp:1,
                 from ../src/amal1.cpp:1:
/usr/include/c++/7/bits/stl_vector.h: In function â€˜void std::vector<_Tp, _Alloc>::_M_range_initialize(_ForwardIterator, _ForwardIterator, std::forward_iterator_tag) [with _ForwardIterator = __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >; _Tp = Bed_Info; _Alloc = std::allocator<Bed_Info>]â€™:
/usr/include/c++/7/bits/stl_vector.h:1324:2: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
  _M_range_initialize(_ForwardIterator __first, _ForwardIterator __last,
  ^~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_vector.h:1324:2: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
/usr/include/c++/7/bits/stl_vector.h: In member function â€˜void Bed_Frame::UpdateValidBedList()â€™:
/usr/include/c++/7/bits/stl_vector.h:1299:23: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
    _M_range_initialize(__first, __last, _IterCategory());
    ~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
In file included from /usr/include/c++/7/vector:69:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/types.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:58,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_struct.h:5,
                 from ../src/CVS_Utils.h:14,
                 from ../src/CVS_Utils.cpp:1,
                 from ../src/amal1.cpp:1:
/usr/include/c++/7/bits/vector.tcc: In member function â€˜void std::vector<_Tp, _Alloc>::_M_realloc_insert(std::vector<_Tp, _Alloc>::iterator, _Args&& ...) [with _Args = {const cv::Scalar_<double>&}; _Tp = cv::Scalar_<double>; _Alloc = std::allocator<cv::Scalar_<double> >]â€™:
/usr/include/c++/7/bits/vector.tcc:394:7: note: parameter passing for argument of type â€˜std::vector<cv::Scalar_<double> >::iterator {aka __gnu_cxx::__normal_iterator<cv::Scalar_<double>*, std::vector<cv::Scalar_<double> > >}â€™ changed in GCC 7.1
       vector<_Tp, _Alloc>::
       ^~~~~~~~~~~~~~~~~~~
In file included from /usr/include/c++/7/vector:64:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/types.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:58,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_struct.h:5,
                 from ../src/CVS_Utils.h:14,
                 from ../src/CVS_Utils.cpp:1,
                 from ../src/amal1.cpp:1:
/usr/include/c++/7/bits/stl_vector.h: In static member function â€˜static std::vector<cv::Scalar_<double> > CVS_Utils::GenerateRandomColors(int)â€™:
/usr/include/c++/7/bits/stl_vector.h:948:21: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<cv::Scalar_<double>*, std::vector<cv::Scalar_<double> > >â€™ changed in GCC 7.1
    _M_realloc_insert(end(), __x);
    ~~~~~~~~~~~~~~~~~^~~~~~~~~~~~
g++ -isystem /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include -isystem /home/ubuntu/VirtuSense/json-develop/include -isystem /usr/include/c++/7 -isystem /usr/include -isystem /home/ubuntu/VirtuSense/alert_dependencies/OpenNI-Linux-Arm-2.3/Include -O3 -pedantic -Wall -Wextra -fmessage-length=0 -Wstrict-aliasing=2 -pthread -std=c++1z -c -o amal2.o ../src/amal2.cpp
In file included from ../src/CVS_AlertMultiThreading.cpp:2:0,
                 from ../src/amal2.cpp:1:
../src/cvui.h:1335:0: warning: ignoring #pragma _CVUI_COMPILE_MESSAGE  [-Wunknown-pragmas]
  #pragma _CVUI_COMPILE_MESSAGE(_CVUI_NO_IMPLEMENTATION_NOTICE)
 
In file included from ../src/amal2.cpp:1:0:
../src/CVS_AlertMultiThreading.cpp: In member function â€˜void Application::task_messaging(CVS_AlertGenerator&, CVS_AlertCurl_Uploader_Simple&, const DynamicSettings&, CVS_AudioPlayer&)â€™:
../src/CVS_AlertMultiThreading.cpp:1873:16: warning: variable â€˜t_currentâ€™ set but not used [-Wunused-but-set-variable]
      struct tm t_current = *localtime(&t);
                ^~~~~~~~~
In file included from ../src/amal2.cpp:2:0:
../src/Bed_Info.cpp: In member function â€˜void Bed_Info::Update(const CVS_3D_Projector&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, float, Vector4, std::chrono::milliseconds)â€™:
../src/Bed_Info.cpp:264:35: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
  if (median_height_history.size() > bed_height_history_frame_number)
      ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/Bed_Info.cpp:271:41: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
  if (lower_median_height_history.size() > bed_height_history_frame_number)
      ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
In file included from ../src/amal2.cpp:2:0:
../src/Bed_Info.cpp:80:249: warning: unused parameter â€˜topview_ShadowCurrent_rawâ€™ [-Wunused-parameter]
 void Bed_Info::Update(const CVS_3D_Projector &threeD_projector, const cv::Mat &mask_topview, const cv::Mat &irFrame, const cv::Mat &topview_ShadowBG, const cv::Mat &topview_ShadowFilled, const cv::Mat &topview_ShadowCurrent_refined, const cv::Mat &topview_ShadowCurrent_raw, const cv::Mat &mask_moving, float wall_angle, Vector4 floor, milliseconds t)
                                                                                                                                                                                                                                                         ^~~~~~~~~~~~~~~~~~~~~~~~~
In file included from ../src/amal2.cpp:2:0:
../src/Bed_Info.cpp:80:310: warning: unused parameter â€˜wall_angleâ€™ [-Wunused-parameter]
 void Bed_Info::Update(const CVS_3D_Projector &threeD_projector, const cv::Mat &mask_topview, const cv::Mat &irFrame, const cv::Mat &topview_ShadowBG, const cv::Mat &topview_ShadowFilled, const cv::Mat &topview_ShadowCurrent_refined, const cv::Mat &topview_ShadowCurrent_raw, const cv::Mat &mask_moving, float wall_angle, Vector4 floor, milliseconds t)
                                                                                                                                                                                                                                                                                                                      ^~~~~~~~~~
../src/Bed_Info.cpp: In static member function â€˜static cv::Mat Bed_Info::GetTZommedBedTopviewMask(const std::vector<Bed_Info>&, double, double, cv::Size)â€™:
../src/Bed_Info.cpp:441:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < bed_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~
../src/Bed_Info.cpp: In static member function â€˜static cv::Mat Bed_Info::GetMaskOfBedLowerRegion(const cv::Mat&, const std::vector<Bed_Info>&)â€™:
../src/Bed_Info.cpp:468:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < Bed_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~
../src/Bed_Info.cpp: In member function â€˜bool Bed_Info::GetIsReallyBed(const cv::Mat&, const CVS_3D_Projector&)â€™:
../src/Bed_Info.cpp:667:69: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mat mask_topview_low_inBed = (topviewHeight & (topviewHeight > 5)) < (Median_height - 20) & mask_bed_target_topView;
                               ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~
In file included from ../src/amal2.cpp:3:0:
../src/CVS_LogWriter.cpp: In member function â€˜void CVS_LogWriter::FileUpdate(std::chrono::milliseconds)â€™:
../src/CVS_LogWriter.cpp:142:45: warning: unused parameter â€˜tâ€™ [-Wunused-parameter]
 void CVS_LogWriter::FileUpdate(milliseconds t)
                                             ^
../src/CVS_LogWriter.cpp: In member function â€˜void CVS_LogWriter::WritrAlarmRecord2(std::chrono::milliseconds, tm)â€™:
../src/CVS_LogWriter.cpp:231:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < tracker_list_current.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_LogWriter.cpp:341:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < furniture_Frame_current.bed_Frame.Bed_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
In file included from ../src/amal2.cpp:4:0:
../src/CVS_Depth_Processor.cpp: In constructor â€˜ProcessDepth3DBody::ProcessDepth3DBody(const DepthValue16*, const Point3D*, int, int, int, cv::Mat&, cv::Mat&)â€™:
../src/CVS_Depth_Processor.cpp:16:23: warning: â€˜ProcessDepth3DBody::bufferDepthâ€™ will be initialized after [-Wreorder]
  const DepthValue16 * bufferDepth;
                       ^~~~~~~~~~~
../src/CVS_Depth_Processor.cpp:15:18: warning:   â€˜const Point3D* ProcessDepth3DBody::buffer3Dâ€™ [-Wreorder]
  const Point3D * buffer3D;
                  ^~~~~~~~
../src/CVS_Depth_Processor.cpp:27:2: warning:   when initialized here [-Wreorder]
  ProcessDepth3DBody(const DepthValue16* pDepthBuffer, const Point3D * p3D_Buffer, int Min_Depth, int Max_Depth, int frame_width, cv::Mat & mat_depth, cv::Mat & mat_depth_8bit/*, const Space3D & space3DMats*/) :
  ^~~~~~~~~~~~~~~~~~
In file included from ../src/amal2.cpp:4:0:
../src/CVS_Depth_Processor.cpp: In member function â€˜virtual void ProcessDepth3DBody::operator()(const cv::Range&) constâ€™:
../src/CVS_Depth_Processor.cpp:58:14: warning: variable â€˜pointâ€™ set but not used [-Wunused-but-set-variable]
      Point3D point = *ptr_3D;
              ^~~~~
In file included from ../src/amal2.cpp:5:0:
../src/CVS_AudioPlayer.cpp: In member function â€˜bool CVS_AudioPlayer::PrepareBuffer(std::__cxx11::string, ALuint&)â€™:
../src/CVS_AudioPlayer.cpp:270:10: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
  if (ret != wave->dataSize) {
      ~~~~^~~~~~~~~~~~~~~~~
../src/CVS_AudioPlayer.cpp:271:68: warning: format â€˜%dâ€™ expects argument of type â€˜intâ€™, but argument 4 has type â€˜AuUint32 {aka long unsigned int}â€™ [-Wformat=]
   fprintf(stderr, "short read: %d, want: %d\n", ret, wave->dataSize);
                                                      ~~~~~~~~~~~~~~^
In file included from ../src/amal2.cpp:8:0:
../src/CVS_AlertCurl_Uploader_Simple.cpp: In member function â€˜void CVS_AlertCurl_Uploader_Simple::AddWarmingEvent(std::mutex&)â€™:
../src/CVS_AlertCurl_Uploader_Simple.cpp:122:66: warning: unused parameter â€˜m_mutexâ€™ [-Wunused-parameter]
 void CVS_AlertCurl_Uploader_Simple::AddWarmingEvent(std::mutex & m_mutex)
                                                                  ^~~~~~~
../src/CVS_AlertCurl_Uploader_Simple.cpp: In member function â€˜void CVS_AlertCurl_Uploader_Simple::ClampListSize()â€™:
../src/CVS_AlertCurl_Uploader_Simple.cpp:275:33: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
  while(json_list_skipped.size() > json_list_skipped_count_limit)
        ~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
In file included from ../src/amal2.cpp:9:0:
../src/CVS_AlertJson.cpp: In static member function â€˜static std::vector<unsigned char> AlertJsonNaive::GetXML(AlertInfo)â€™:
../src/CVS_AlertJson.cpp:33:12: warning: statement has no effect [-Wunused-value]
  alertInfo.realworld_timestamp;
  ~~~~~~~~~~^~~~~~~~~~~~~~~~~~~
In file included from ../src/amal2.cpp:12:0:
../src/CVS_ID_Assigner.cpp: In constructor â€˜CVS_ID_Assigner::CVS_ID_Assigner(int)â€™:
../src/CVS_ID_Assigner.cpp:4:38: warning: unused parameter â€˜N_idsâ€™ [-Wunused-parameter]
 CVS_ID_Assigner::CVS_ID_Assigner(int N_ids)
                                      ^~~~~
In file included from ../src/amal2.cpp:13:0:
../src/CVS_MaskAccumulator.cpp: In member function â€˜void CVS_MaskAccumulator::Update(const cv::Mat&)â€™:
../src/CVS_MaskAccumulator.cpp:27:29: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
  if (unit_mask_queue.size() > bufferSize)
      ~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~
In file included from ../src/CVS_AlertMultiThreading.cpp:1:0,
                 from ../src/amal2.cpp:1:
../src/CVS_AlertMultiThreading.h: In instantiation of â€˜void DataSharingBuffer<T>::Write(const T&, std::mutex&) [with T = Buffer_BG_updator2ForeTracker]â€™:
../src/CVS_AlertMultiThreading.cpp:549:76:   required from here
../src/CVS_AlertMultiThreading.h:376:34: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
    if (N_owner_list[i] == 0 && i != index_latest_updated)
                                ~~^~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_AlertMultiThreading.h: In instantiation of â€˜void DataSharingBuffer<T>::Write(const T&, std::mutex&) [with T = Buffer_StreamReader2BG_updator_and_foreTracker]â€™:
../src/CVS_AlertMultiThreading.cpp:811:31:   required from here
../src/CVS_AlertMultiThreading.h:376:34: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
../src/CVS_AlertMultiThreading.h: In instantiation of â€˜void DataSharingBuffer<T>::Write(const T&, std::mutex&) [with T = Buffer_forReviewVideo]â€™:
../src/CVS_AlertMultiThreading.cpp:813:163:   required from here
../src/CVS_AlertMultiThreading.h:376:34: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
../src/CVS_AlertMultiThreading.h: In instantiation of â€˜void DataSharingBuffer<T>::Write(const T&, std::mutex&) [with T = Buffer_forDataRecording]â€™:
../src/CVS_AlertMultiThreading.cpp:817:170:   required from here
../src/CVS_AlertMultiThreading.h:376:34: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
../src/CVS_AlertMultiThreading.h: In instantiation of â€˜void DataSharingBuffer<T>::Write(const T&, std::mutex&) [with T = Buffer_foreTracker2AlertGenerator_and_ViolentGenerator]â€™:
../src/CVS_AlertMultiThreading.cpp:1086:105:   required from here
../src/CVS_AlertMultiThreading.h:376:34: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
In file included from ../src/CVS_LogWriter.h:12:0,
                 from ../src/CVS_AlertMultiThreading.h:40,
                 from ../src/CVS_AlertMultiThreading.cpp:1,
                 from ../src/amal2.cpp:1:
../src/rapidxml_print.hpp: In instantiation of â€˜OutIt rapidxml::internal::print_attributes(OutIt, const rapidxml::xml_node<Ch>*, int) [with OutIt = std::ostream_iterator<char, char, std::char_traits<char> >; Ch = char]â€™:
../src/rapidxml_print.hpp:278:35:   required from â€˜OutIt rapidxml::internal::print_element_node(OutIt, const rapidxml::xml_node<Ch>*, int, int) [with OutIt = std::ostream_iterator<char, char, std::char_traits<char> >; Ch = char]â€™
../src/rapidxml_print.hpp:147:41:   required from â€˜OutIt rapidxml::internal::print_node(OutIt, const rapidxml::xml_node<Ch>*, int, int) [with OutIt = std::ostream_iterator<char, char, std::char_traits<char> >; Ch = char]â€™
../src/rapidxml_print.hpp:417:36:   required from â€˜OutIt rapidxml::print(OutIt, const rapidxml::xml_node<Ch>&, int) [with OutIt = std::ostream_iterator<char, char, std::char_traits<char> >; Ch = char]â€™
../src/rapidxml_print.hpp:430:14:   required from â€˜std::basic_ostream<Ch>& rapidxml::print(std::basic_ostream<Ch>&, const rapidxml::xml_node<Ch>&, int) [with Ch = char]â€™
../src/rapidxml_print.hpp:441:21:   required from â€˜std::basic_ostream<Ch>& rapidxml::operator<<(std::basic_ostream<Ch>&, const rapidxml::xml_node<Ch>&) [with Ch = char]â€™
../src/CVS_LogWriter.cpp:106:24:   required from here
../src/rapidxml_print.hpp:205:80: warning: unused parameter â€˜flagsâ€™ [-Wunused-parameter]
         inline OutIt print_attributes(OutIt out, const xml_node<Ch> *node, int flags)
                                                                                ^~~~~
In file included from /usr/include/c++/7/vector:69:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/types.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:58,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_BG_Subtractor.h:5,
                 from ../src/CVS_AlertMultiThreading.h:29,
                 from ../src/CVS_AlertMultiThreading.cpp:1,
                 from ../src/amal2.cpp:1:
/usr/include/c++/7/bits/vector.tcc: In member function â€˜void std::vector<_Tp, _Alloc>::_M_realloc_insert(std::vector<_Tp, _Alloc>::iterator, _Args&& ...) [with _Args = {const cv::Scalar_<double>&}; _Tp = cv::Scalar_<double>; _Alloc = std::allocator<cv::Scalar_<double> >]â€™:
/usr/include/c++/7/bits/vector.tcc:394:7: note: parameter passing for argument of type â€˜std::vector<cv::Scalar_<double> >::iterator {aka __gnu_cxx::__normal_iterator<cv::Scalar_<double>*, std::vector<cv::Scalar_<double> > >}â€™ changed in GCC 7.1
       vector<_Tp, _Alloc>::
       ^~~~~~~~~~~~~~~~~~~
In file included from /usr/include/c++/7/vector:64:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/types.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:58,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_BG_Subtractor.h:5,
                 from ../src/CVS_AlertMultiThreading.h:29,
                 from ../src/CVS_AlertMultiThreading.cpp:1,
                 from ../src/amal2.cpp:1:
/usr/include/c++/7/bits/stl_vector.h: In member function â€˜int CVS_ID_Assigner::Assign()â€™:
/usr/include/c++/7/bits/stl_vector.h:948:21: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<cv::Scalar_<double>*, std::vector<cv::Scalar_<double> > >â€™ changed in GCC 7.1
    _M_realloc_insert(end(), __x);
    ~~~~~~~~~~~~~~~~~^~~~~~~~~~~~
g++ -isystem /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include -isystem /home/ubuntu/VirtuSense/json-develop/include -isystem /usr/include/c++/7 -isystem /usr/include -isystem /home/ubuntu/VirtuSense/alert_dependencies/OpenNI-Linux-Arm-2.3/Include -O3 -pedantic -Wall -Wextra -fmessage-length=0 -Wstrict-aliasing=2 -pthread -std=c++1z -c -o amal3.o ../src/amal3.cpp
In file included from ../src/depthStreamReaderMain.cpp:59:0,
                 from ../src/amal3.cpp:12:
../src/cvui.h:1342:0: warning: ignoring #pragma _CVUI_COMPILE_MESSAGE  [-Wunknown-pragmas]
  #pragma _CVUI_COMPILE_MESSAGE(_CVUI_IMPLEMENTATION_NOTICE)
 
In file included from ../src/amal3.cpp:3:0:
../src/CVS_Frame_Refiner.cpp: In static member function â€˜static void CVS_Frame_Refiner::UpdateBuffer(std::__cxx11::list<cv::Mat>&, const cv::Mat&, int)â€™:
../src/CVS_Frame_Refiner.cpp:34:19: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
  if (queue.size() > qsize_limit)
      ~~~~~~~~~~~~~^~~~~~~~~~~~~
In file included from ../src/amal3.cpp:4:0:
../src/CVS_Frame_Filler.cpp: In member function â€˜void CVS_Frame_Filler::UpdateSimple(const cv::Mat&, std::mutex&)â€™:
../src/CVS_Frame_Filler.cpp:69:86: warning: suggest parentheses around arithmetic in operand of â€˜|â€™ [-Wparentheses]
   filledFrame_last = (mat_lower & mask_overlap) | (filledFrame_last | current_frame) &mask_non_overlap;
                                                   ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~
../src/CVS_Frame_Filler.cpp:73:29: warning: suggest parentheses around arithmetic in operand of â€˜|â€™ [-Wparentheses]
   filledFrame = filledFrame & mask_update | filledFrame_temp & (~mask_update);
                 ~~~~~~~~~~~~^~~~~~~~~~~~~
In file included from ../src/amal3.cpp:5:0:
../src/Furniture_Frame.cpp: In static member function â€˜static void Furniture_Frame::PrintFrameInfo(const Furniture_Frame&, const std::vector<Person_Info>&, const std::vector<ForeInfo>&)â€™:
../src/Furniture_Frame.cpp:26:22: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
    for (int i = 0; i < furniture_Frame.bed_Frame.Bed_list.size(); i++)
                    ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
In file included from ../src/amal3.cpp:5:0:
../src/Furniture_Frame.cpp:36:282: warning: format â€˜%sâ€™ expects argument of type â€˜char*â€™, but argument 8 has type â€˜string {aka std::__cxx11::basic_string<char>}â€™ [-Wformat=]
     printf(" Bed ID: %d, Center: %1.1f m %1.1f m, angle: %2.1f, length: %1.1f m, height: %u cm, faceSeen: %s. \n", i + 1, p_bed_center.X, p_bed_center.Z, furniture_Frame.bed_Frame.Bed_list[i].Rect_bed.angle, length, furniture_Frame.bed_Frame.Bed_list[i].Median_height, str_faceSeen);
                                                                                                                                                                                                                                                                                          ^
In file included from ../src/amal3.cpp:5:0:
../src/Furniture_Frame.cpp:33:11: warning: unused variable â€˜widthâ€™ [-Wunused-variable]
     float width = furniture_Frame.bed_Frame.Bed_list[i].Rect_bed.size.width * R_DownSample / 100;
           ^~~~~
In file included from ../src/amal3.cpp:5:0:
../src/Furniture_Frame.cpp:42:22: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
    for (int i = 0; i < furniture_Frame.chair_Frame.list.size(); i++)
                    ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/Furniture_Frame.cpp:56:22: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
    for (int i = 0; i < person_Info_list.size(); i++)
                    ~~^~~~~~~~~~~~~~~~~~~~~~~~~
../src/Furniture_Frame.cpp:62:309: warning: format â€˜%sâ€™ expects argument of type â€˜char*â€™, but argument 11 has type â€˜string {aka std::__cxx11::basic_string<char>}â€™ [-Wformat=]
      printf(" Patient ID: %d, N_Pixels: %d, Center: %1.1f m %1.1f m %1.1f m, height_max: %3.1f cm, height_median: %3.1f cm, dis_max: %3.1f cm, dis_median: %3.1f cm. isInbed: %s.\n", i + 1, p.pixel_number, p.center.x, p.center.y, p.center.z, p.height_max, p.height_median, p.dis_max, p.dis_median, str_isInbed);
                                                                                                                                                                                                                                                                                                                     ^
../src/Furniture_Frame.cpp:70:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
    for (int i = 0; i< fore_list.size(); i++)
                    ~^~~~~~~~~~~~~~~~~~
../src/Furniture_Frame.cpp:78:363: warning: format â€˜%dâ€™ expects argument of type â€˜intâ€™, but argument 4 has type â€˜doubleâ€™ [-Wformat=]
     printf(" ForeIndex: %d, ForeID: %d, N_Pixels: %d, Center: %1.1f m %1.1f m, height_max: %3.1f cm, height_median: %3.1f cm, shadowArea: %1.2f m^2, tracked_frame_number: %d.\n", i + 1, foreInfo.TrackingID, foreInfo.shadowArea, foreInfo.CenterOnFloor.x, foreInfo.CenterOnFloor.y, foreInfo.MaxHeight, foreInfo.MedianHeight, shadowArea, foreInfo.TrackedFrameNumber);
                                                                                                                                                                                                                ~~~~~~~~~~~~~~~~~~~                                                                                                                                        ^
../src/Furniture_Frame.cpp:73:26: warning: variable â€˜p_fore_centerâ€™ set but not used [-Wunused-but-set-variable]
     VST_CameraSpacePoint p_fore_center;
                          ^~~~~~~~~~~~~
../src/Furniture_Frame.cpp: In static member function â€˜static void Furniture_Frame::DetectFaceInBed(const cv::Mat&, Furniture_Frame&, const Projected3D&)â€™:
../src/Furniture_Frame.cpp:102:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < furniture_Frame.bed_Frame.Bed_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/Furniture_Frame.cpp:97:7: warning: unused variable â€˜foundFaceInbedâ€™ [-Wunused-variable]
  bool foundFaceInbed = false;
       ^~~~~~~~~~~~~~
In file included from ../src/amal3.cpp:7:0:
../src/CVS_BG_Subtractor.cpp: In member function â€˜void CVS_BG_Subtractor::update(const cv::Mat&)â€™:
../src/CVS_BG_Subtractor.cpp:55:8: warning: unused variable â€˜update_bg_modelâ€™ [-Wunused-variable]
   bool update_bg_model = true;
        ^~~~~~~~~~~~~~~
../src/CVS_BG_Subtractor.cpp:61:8: warning: unused variable â€˜update_bg_modelâ€™ [-Wunused-variable]
   bool update_bg_model = true;
        ^~~~~~~~~~~~~~~
../src/CVS_BG_Subtractor.cpp: In member function â€˜void CVS_BG_Subtractor::update(const cv::Mat&, std::mutex&)â€™:
../src/CVS_BG_Subtractor.cpp:90:8: warning: unused variable â€˜update_bg_modelâ€™ [-Wunused-variable]
   bool update_bg_model = true;
        ^~~~~~~~~~~~~~~
../src/CVS_BG_Subtractor.cpp:97:8: warning: unused variable â€˜update_bg_modelâ€™ [-Wunused-variable]
   bool update_bg_model = true;
        ^~~~~~~~~~~~~~~
../src/CVS_BG_Subtractor.cpp: In member function â€˜void CVS_BG_Subtractor::update(const cv::Mat&, const cv::Mat&)â€™:
../src/CVS_BG_Subtractor.cpp:123:43: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
   cv::Mat Mask_inheirt_BG = current_frame == 0 & Mask;
                             ~~~~~~~~~~~~~~^~~~
../src/CVS_BG_Subtractor.cpp:128:8: warning: unused variable â€˜update_bg_modelâ€™ [-Wunused-variable]
   bool update_bg_model = true;
        ^~~~~~~~~~~~~~~
In file included from ../src/amal3.cpp:9:0:
../src/CVS_3D_Projector.cpp: In constructor â€˜CVS_3D_Projector::Par_Process_fast(const Space3D&, Vector4)::CPar_GetShadow::CPar_GetShadow(cv::Mat&, cv::Mat&, cv::Mat&, cv::Mat&, cv::Mat&)â€™:
../src/CVS_3D_Projector.cpp:140:181: warning: unused parameter â€˜mat_shdw_dencityâ€™ [-Wunused-parameter]
   CPar_GetShadow(cv::Mat & mat_distance_to_floor, /*cv::Mat & M_shadow_row, cv::Mat & M_shadow_col,*/ cv::Mat & M_shadow_row_corrected, cv::Mat & M_shadow_col_corrected, cv::Mat & mat_shdw_dencity, cv::Mat & mat_height_shadow_corrected) :
                                                                                                                                                                                     ^~~~~~~~~~~~~~~~
In file included from ../src/amal3.cpp:11:0:
../src/CVS_Wall_Detector.cpp: In member function â€˜void CVS_Wall_Detector::update(const Space3D&, const CVS_3D_Projector&)â€™:
../src/CVS_Wall_Detector.cpp:97:31: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   if (wall_angle_queue.size() > wall_angle_queue_size_limit)
       ~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Wall_Detector.cpp: In member function â€˜float CVS_Wall_Detector::getMainWallAngle(const Space3D&, const Shadow_Mats&)â€™:
../src/CVS_Wall_Detector.cpp:218:62: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mat Wall_shadow_line = ShadowMats.mat_distance2floor_topview> 100 & ShadowMats.mat_distance2floor_topview < 250;  //mat_height_shadow_corrected
                         ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~
../src/CVS_Wall_Detector.cpp:216:58: warning: unused parameter â€˜space3DMatsâ€™ [-Wunused-parameter]
 float CVS_Wall_Detector::getMainWallAngle(const Space3D &space3DMats, const Shadow_Mats &ShadowMats)
                                                          ^~~~~~~~~~~
../src/CVS_Wall_Detector.cpp: In member function â€˜float CVS_Wall_Detector::getMainWallAngleFromConvexHull(const cv::Mat&, const std::vector<cv::Point_<int> >&)â€™:
../src/CVS_Wall_Detector.cpp:274:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < convexHullPoints.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Wall_Detector.cpp: In member function â€˜std::vector<cv::Point_<int> > CVS_Wall_Detector::SimplifyConvexHull(const std::vector<cv::Point_<int> >&)â€™:
../src/CVS_Wall_Detector.cpp:379:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 1; i < convexHullPoints.size() - 1; i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Wall_Detector.cpp:384:14: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
    if (angle > angle_TH & angle < M_PI - angle_TH)
        ~~~~~~^~~~~~~~~~
In file included from ../src/depthStreamReaderMain.cpp:59:0,
                 from ../src/amal3.cpp:12:
../src/cvui.h: In function â€˜void cvui::render::button(cvui::cvui_block_t&, int, cv::Rect&, const cv::String&)â€™:
../src/cvui.h:1876:90: warning: unused parameter â€˜theLabelâ€™ [-Wunused-parameter]
  void button(cvui_block_t& theBlock, int theState, cv::Rect& theShape, const cv::String& theLabel) {
                                                                                          ^~~~~~~~
../src/cvui.h: At global scope:
../src/cvui.h:1909:3: warning: extra â€˜;â€™ [-Wpedantic]
  };
   ^
../src/cvui.h: In function â€˜void cvui::render::trackbarPath(cvui::cvui_block_t&, int, cv::Rect&, double, const cvui::internal::TrackbarParams&, cv::Rect&)â€™:
../src/cvui.h:1979:68: warning: unused parameter â€˜theShapeâ€™ [-Wunused-parameter]
  void trackbarPath(cvui_block_t& theBlock, int theState, cv::Rect& theShape, double theValue, const internal::TrackbarParams &theParams, cv::Rect& theWorkingArea) {
                                                                    ^~~~~~~~
../src/cvui.h:1979:85: warning: unused parameter â€˜theValueâ€™ [-Wunused-parameter]
  void trackbarPath(cvui_block_t& theBlock, int theState, cv::Rect& theShape, double theValue, const internal::TrackbarParams &theParams, cv::Rect& theWorkingArea) {
                                                                                     ^~~~~~~~
../src/cvui.h:1979:127: warning: unused parameter â€˜theParamsâ€™ [-Wunused-parameter]
  void trackbarPath(cvui_block_t& theBlock, int theState, cv::Rect& theShape, double theValue, const internal::TrackbarParams &theParams, cv::Rect& theWorkingArea) {
                                                                                                                               ^~~~~~~~~
../src/cvui.h: In function â€˜void cvui::render::trackbarSteps(cvui::cvui_block_t&, int, cv::Rect&, double, const cvui::internal::TrackbarParams&, cv::Rect&)â€™:
../src/cvui.h:1990:49: warning: unused parameter â€˜theStateâ€™ [-Wunused-parameter]
  void trackbarSteps(cvui_block_t& theBlock, int theState, cv::Rect& theShape, double theValue, const internal::TrackbarParams &theParams, cv::Rect& theWorkingArea) {
                                                 ^~~~~~~~
../src/cvui.h:1990:86: warning: unused parameter â€˜theValueâ€™ [-Wunused-parameter]
  void trackbarSteps(cvui_block_t& theBlock, int theState, cv::Rect& theShape, double theValue, const internal::TrackbarParams &theParams, cv::Rect& theWorkingArea) {
                                                                                      ^~~~~~~~
../src/cvui.h: In function â€˜void cvui::render::trackbarSegments(cvui::cvui_block_t&, int, cv::Rect&, double, const cvui::internal::TrackbarParams&, cv::Rect&)â€™:
../src/cvui.h:2024:52: warning: unused parameter â€˜theStateâ€™ [-Wunused-parameter]
  void trackbarSegments(cvui_block_t& theBlock, int theState, cv::Rect& theShape, double theValue, const internal::TrackbarParams &theParams, cv::Rect& theWorkingArea) {
                                                    ^~~~~~~~
../src/cvui.h:2024:89: warning: unused parameter â€˜theValueâ€™ [-Wunused-parameter]
  void trackbarSegments(cvui_block_t& theBlock, int theState, cv::Rect& theShape, double theValue, const internal::TrackbarParams &theParams, cv::Rect& theWorkingArea) {
                                                                                         ^~~~~~~~
../src/cvui.h: In function â€˜void cvui::handleMouse(int, int, int, int, void*)â€™:
../src/cvui.h:2458:56: warning: unused parameter â€˜theFlagsâ€™ [-Wunused-parameter]
 void handleMouse(int theEvent, int theX, int theY, int theFlags, void* theData) {
                                                        ^~~~~~~~
In file included from ../src/amal3.cpp:13:0:
../src/CVS_Bed_Detector.cpp: In member function â€˜void CVS_Bed_Detector::update(const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const CVS_3D_Projector&, Vector4, float, bool, bool, std::chrono::milliseconds)â€™:
../src/CVS_Bed_Detector.cpp:109:38: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mask_chair_topview = (topviewHeight > chairHeightLowTH & topviewHeight < chairHeightHighTH) - MaskBed_extened_topview; //- Mask_bed_topview; //Shadow
                        ~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:131:174: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mat Mask_tray_cameraview = mask_horizontal & ~(threeD_projector.projected3D_on_floor.Distance_8Bit < trayHeightLowTH) & threeD_projector.projected3D_on_floor.Distance_8Bit < trayHeightHighTH;
                                                                                                                          ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:143:103: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mask_vertical_topview = Mask_vertical_topview & threeD_projector.mat_distance2floor_shadow_corrected < trayHeightHighTH & threeD_projector.mat_distance2floor_shadow_corrected > 20;
                                                  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:143:177: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mask_vertical_topview = Mask_vertical_topview & threeD_projector.mat_distance2floor_shadow_corrected < trayHeightHighTH & threeD_projector.mat_distance2floor_shadow_corrected > 20;
                                                                                                                            ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~
../src/CVS_Bed_Detector.cpp: In member function â€˜void CVS_Bed_Detector::update(const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const CVS_3D_Projector&, Vector4, float, bool, bool, std::chrono::milliseconds, std::mutex&)â€™:
../src/CVS_Bed_Detector.cpp:321:38: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mask_chair_topview = (topviewHeight > chairHeightLowTH & topviewHeight < chairHeightHighTH) - MaskBed_extened_topview; //- Mask_bed_topview; //Shadow
                        ~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:343:174: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mat Mask_tray_cameraview = mask_horizontal & ~(threeD_projector.projected3D_on_floor.Distance_8Bit < trayHeightLowTH) & threeD_projector.projected3D_on_floor.Distance_8Bit < trayHeightHighTH;
                                                                                                                          ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:355:103: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mask_vertical_topview = Mask_vertical_topview & threeD_projector.mat_distance2floor_shadow_corrected < trayHeightHighTH & threeD_projector.mat_distance2floor_shadow_corrected > 20;
                                                  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:355:177: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mask_vertical_topview = Mask_vertical_topview & threeD_projector.mat_distance2floor_shadow_corrected < trayHeightHighTH & threeD_projector.mat_distance2floor_shadow_corrected > 20;
                                                                                                                            ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~
../src/CVS_Bed_Detector.cpp: In member function â€˜Bed_Frame CVS_Bed_Detector::GetBed_improved(std::vector<Bed_Info>, const cv::Mat&, const CVS_3D_Projector&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, Vector4, float, bool, bool)â€™:
../src/CVS_Bed_Detector.cpp:997:35: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  cv::Mat mat_mask_all = (ShadowBG > bedHeightLowTH & ShadowBG < bedHeightHighTH) - Wall_curtain_shadow;
                          ~~~~~~~~~^~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:999:39: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  cv::Mat mat_mask_curtain = (ShadowBG > 180 & ShadowBG < 220);
                              ~~~~~~~~~^~~~~
../src/CVS_Bed_Detector.cpp:1001:46: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  cv::Mat mat_mask_curtain_shadow = (ShadowBG > 180 & ShadowBG < 220);
                                     ~~~~~~~~~^~~~~
../src/CVS_Bed_Detector.cpp:1015:31: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
  if (it != bed_list_pre.end() && it != bed_list_pre.begin() || foundDoubtfulBed)
      ~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:1154:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < bed_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In member function â€˜Bed_Frame CVS_Bed_Detector::GetBed_improved(std::vector<Bed_Info>, const cv::Mat&, const CVS_3D_Projector&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, Vector4, float, bool, bool, cv::Mat&)â€™:
../src/CVS_Bed_Detector.cpp:1192:35: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  cv::Mat mat_mask_all = (ShadowBG > bedHeightLowTH & ShadowBG < bedHeightHighTH) - Wall_curtain_shadow;
                          ~~~~~~~~~^~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:1194:39: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  cv::Mat mat_mask_curtain = (ShadowBG > 180 & ShadowBG < 220);
                              ~~~~~~~~~^~~~~
../src/CVS_Bed_Detector.cpp:1196:46: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  cv::Mat mat_mask_curtain_shadow = (ShadowBG > 180 & ShadowBG < 220);
                                     ~~~~~~~~~^~~~~
../src/CVS_Bed_Detector.cpp:1210:31: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
  if (it != bed_list_pre.end() && it != bed_list_pre.begin() || foundDoubtfulBed)
      ~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:1357:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < bed_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<cv::Rect_<int> > CVS_Bed_Detector::GetBeds_naive(const cv::Mat&)â€™:
../src/CVS_Bed_Detector.cpp:1416:56: warning: comparison is always true due to limited range of data type [-Wtype-limits]
   uchar Value = ((uchar)(Vresult.at<float>(0, i) / 10) <= 255) ? (uchar)(Vresult.at<float>(0, i) / 10) : 255;
                  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~
../src/CVS_Bed_Detector.cpp:1419:16: warning: comparison is always true due to limited range of data type [-Wtype-limits]
   if (Row2plot >= 0 && Row2plot < histImage2.rows)
       ~~~~~~~~~^~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<cv::Rect_<int> > CVS_Bed_Detector::GetBeds_naive(const cv::Mat&, cv::Mat&)â€™:
../src/CVS_Bed_Detector.cpp:1515:56: warning: comparison is always true due to limited range of data type [-Wtype-limits]
   uchar Value = ((uchar)(Vresult.at<float>(0, i) / 10) <= 255) ? (uchar)(Vresult.at<float>(0, i) / 10) : 255;
                  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~
../src/CVS_Bed_Detector.cpp:1518:16: warning: comparison is always true due to limited range of data type [-Wtype-limits]
   if (Row2plot >= 0 && Row2plot < histImage2.rows)
       ~~~~~~~~~^~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<cv::Rect_<int> > CVS_Bed_Detector::GetBeds_refine(const cv::Mat&, std::vector<cv::Rect_<int> >)â€™:
../src/CVS_Bed_Detector.cpp:1596:49: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
   cv::Mat mask_topview_refined = height_topview > bedHeightLowTH & height_topview < bedHeightHighTH;
                                  ~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:1597:47: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
   cv::Mat mask_topview_lower = height_topview > bedHeightLowTH & height_topview < (bedHeightLowTH + bedHeightHighTH) * 0.5;
                                ~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:1598:20: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for(int i = 0; i < bed_rect_list.size(); i++)
                  ~~^~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<cv::Rect_<int> > CVS_Bed_Detector::GetBeds_refine(const cv::Mat&, std::vector<cv::Rect_<int> >, cv::Mat&)â€™:
../src/CVS_Bed_Detector.cpp:1646:49: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
   cv::Mat mask_topview_refined = height_topview > bedHeightLowTH & height_topview < bedHeightHighTH;
                                  ~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:1647:47: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
   cv::Mat mask_topview_lower = height_topview > bedHeightLowTH & height_topview < (bedHeightLowTH + bedHeightHighTH) * 0.5;
                                ~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:1648:20: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for(int i = 0; i < bed_rect_list.size(); i++)
                  ~~^~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::GetOptimisedBedInfoList(const CVS_3D_Projector&, const cv::Mat&, const cv::Mat&, const cv::Mat&, std::vector<cv::Rect_<int> >, float, Vector4, bool&)â€™:
../src/CVS_Bed_Detector.cpp:1690:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < bed_rect_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:1685:84: warning: unused parameter â€˜threeD_projectorâ€™ [-Wunused-parameter]
 vector<Bed_Info> CVS_Bed_Detector::GetOptimisedBedInfoList(const CVS_3D_Projector &threeD_projector, const cv::Mat &mask_topview, const cv::Mat &ShadowCurrent_refined, const Mat &mask_floor_topview, vector<cv::Rect> bed_rect_list, float wall_angle, Vector4 floor, bool &foundDoubtfulBed)
                                                                                    ^~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:1685:146: warning: unused parameter â€˜ShadowCurrent_refinedâ€™ [-Wunused-parameter]
 vector<Bed_Info> CVS_Bed_Detector::GetOptimisedBedInfoList(const CVS_3D_Projector &threeD_projector, const cv::Mat &mask_topview, const cv::Mat &ShadowCurrent_refined, const Mat &mask_floor_topview, vector<cv::Rect> bed_rect_list, float wall_angle, Vector4 floor, bool &foundDoubtfulBed)
                                                                                                                                                  ^~~~~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:1685:258: warning: unused parameter â€˜floorâ€™ [-Wunused-parameter]
 vector<Bed_Info> CVS_Bed_Detector::GetOptimisedBedInfoList(const CVS_3D_Projector &threeD_projector, const cv::Mat &mask_topview, const cv::Mat &ShadowCurrent_refined, const Mat &mask_floor_topview, vector<cv::Rect> bed_rect_list, float wall_angle, Vector4 floor, bool &foundDoubtfulBed)
                                                                                                                                                                                                                                                                  ^~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static Bed_Info CVS_Bed_Detector::OptimiseBedByRotation_simple(const cv::Mat&, const cv::Mat&, cv::Rect, float)â€™:
../src/CVS_Bed_Detector.cpp:1879:9: warning: variable â€˜area_Mat_bed_currentâ€™ set but not used [-Wunused-but-set-variable]
  double area_Mat_bed_current = optimised_area;
         ^~~~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:1913:18: warning: variable â€˜R_bed_optimosed1â€™ set but not used [-Wunused-but-set-variable]
  cv::RotatedRect R_bed_optimosed1 = cv::RotatedRect(massCentre, SizeOfBed, optimize_rot_angle);
                  ^~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In constructor â€˜CVS_Bed_Detector::GetFurnitureList(const cv::Mat&, int)::CPar_GetChairList::CPar_GetChairList(cv::Mat&, int, std::vector<std::vector<cv::Point_<int> > >&, OtherFurniture_Frame&)â€™:
../src/CVS_Bed_Detector.cpp:1954:9: warning: â€˜CVS_Bed_Detector::GetFurnitureList(const cv::Mat&, int)::CPar_GetChairList::Maskâ€™ will be initialized after [-Wreorder]
   Mat & Mask;
         ^~~~
../src/CVS_Bed_Detector.cpp:1953:7: warning:   â€˜int CVS_Bed_Detector::GetFurnitureList(const cv::Mat&, int)::CPar_GetChairList::AreaThâ€™ [-Wreorder]
   int AreaTh;
       ^~~~~~
../src/CVS_Bed_Detector.cpp:1957:3: warning:   when initialized here [-Wreorder]
   CPar_GetChairList(Mat & M, int th, vector<vector<Point>> &contrs, OtherFurniture_Frame & furniture_Frame) :
   ^~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In constructor â€˜CVS_Bed_Detector::GetTrayFrame(const cv::Mat&, int)::CPar_GetTrayList::CPar_GetTrayList(cv::Mat&, int, std::vector<std::vector<cv::Point_<int> > >&, TrayFrame&)â€™:
../src/CVS_Bed_Detector.cpp:2021:9: warning: â€˜CVS_Bed_Detector::GetTrayFrame(const cv::Mat&, int)::CPar_GetTrayList::Maskâ€™ will be initialized after [-Wreorder]
   Mat & Mask;
         ^~~~
../src/CVS_Bed_Detector.cpp:2020:7: warning:   â€˜int CVS_Bed_Detector::GetTrayFrame(const cv::Mat&, int)::CPar_GetTrayList::AreaThâ€™ [-Wreorder]
   int AreaTh;
       ^~~~~~
../src/CVS_Bed_Detector.cpp:2024:3: warning:   when initialized here [-Wreorder]
   CPar_GetTrayList(Mat & M, int th, vector<vector<Point>> &contrs, TrayFrame & tray_Frame) :
   ^~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::doHungarianAlg(const std::vector<Bed_Info>&, std::vector<Bed_Info>, CVS_ID_Assigner&)â€™:
../src/CVS_Bed_Detector.cpp:2169:8: warning: variable â€˜foundMathingâ€™ set but not used [-Wunused-but-set-variable]
   bool foundMathing = false;
        ^~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::UpdateBedInfo(const CVS_3D_Projector&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, std::vector<Bed_Info>, float, Vector4, std::chrono::milliseconds)â€™:
../src/CVS_Bed_Detector.cpp:2290:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < bed_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:2289:10: warning: variable â€˜colorâ€™ set but not used [-Wunused-but-set-variable]
   Scalar color = Scalar(255);
          ^~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::UpdateBedFilledRatio(std::vector<Bed_Info>, cv::Mat)â€™:
../src/CVS_Bed_Detector.cpp:2309:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < bed_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:2308:10: warning: variable â€˜colorâ€™ set but not used [-Wunused-but-set-variable]
   Scalar color = Scalar(255);
          ^~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::RemoveNonExistingBeds(std::vector<Bed_Info>, CVS_ID_Assigner&, bool&)â€™:
../src/CVS_Bed_Detector.cpp:2333:12: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   while (i != bed_list.size())
          ~~^~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::RemoveOverlappedBeds(std::vector<Bed_Info>, CVS_ID_Assigner&, bool&)â€™:
../src/CVS_Bed_Detector.cpp:2368:22: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
    for (int i = 0; i < bed_list.size(); i++)
                    ~~^~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:2371:25: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
     for (int j = i+1; j < bed_list.size(); j++)
                       ~~^~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::RemoveBedsWithAbnormalHeight(std::vector<Bed_Info>, CVS_ID_Assigner&, bool&)â€™:
../src/CVS_Bed_Detector.cpp:2425:12: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   while (i != bed_list.size())
          ~~^~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::RemoveDoubtfulBeds(std::vector<Bed_Info>, CVS_ID_Assigner&, bool&)â€™:
../src/CVS_Bed_Detector.cpp:2447:11: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
  while (i != bed_list.size())
         ~~^~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp:2444:120: warning: unused parameter â€˜refreshFlagâ€™ [-Wunused-parameter]
 vector<Bed_Info> CVS_Bed_Detector::RemoveDoubtfulBeds(vector<Bed_Info> bed_list, CVS_ID_Assigner & ID_Assigner, bool & refreshFlag)
                                                                                                                        ^~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::MarkExtraBedsDoubtful(std::vector<Bed_Info>)â€™:
../src/CVS_Bed_Detector.cpp:2483:40: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = N_bed_tracking_limit; i < validBeds.size(); i++)
                                      ~~^~~~~~~~~~~~~~~~~~
../src/CVS_Bed_Detector.cpp: In static member function â€˜static cv::Mat CVS_Bed_Detector::GetBedMinHeightMap(const std::vector<Bed_Info>&, const cv::Mat&)â€™:
../src/CVS_Bed_Detector.cpp:2518:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < bed_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~
In file included from ../src/heartbeat.cpp:7:0,
                 from ../src/amal3.cpp:2:
../src/rapidxml_print.hpp: In instantiation of â€˜OutIt rapidxml::internal::print_attributes(OutIt, const rapidxml::xml_node<Ch>*, int) [with OutIt = std::ostream_iterator<char, char, std::char_traits<char> >; Ch = char]â€™:
../src/rapidxml_print.hpp:278:35:   required from â€˜OutIt rapidxml::internal::print_element_node(OutIt, const rapidxml::xml_node<Ch>*, int, int) [with OutIt = std::ostream_iterator<char, char, std::char_traits<char> >; Ch = char]â€™
../src/rapidxml_print.hpp:147:41:   required from â€˜OutIt rapidxml::internal::print_node(OutIt, const rapidxml::xml_node<Ch>*, int, int) [with OutIt = std::ostream_iterator<char, char, std::char_traits<char> >; Ch = char]â€™
../src/rapidxml_print.hpp:417:36:   required from â€˜OutIt rapidxml::print(OutIt, const rapidxml::xml_node<Ch>&, int) [with OutIt = std::ostream_iterator<char, char, std::char_traits<char> >; Ch = char]â€™
../src/rapidxml_print.hpp:430:14:   required from â€˜std::basic_ostream<Ch>& rapidxml::print(std::basic_ostream<Ch>&, const rapidxml::xml_node<Ch>&, int) [with Ch = char]â€™
../src/rapidxml_print.hpp:441:21:   required from â€˜std::basic_ostream<Ch>& rapidxml::operator<<(std::basic_ostream<Ch>&, const rapidxml::xml_node<Ch>&) [with Ch = char]â€™
../src/heartbeat.cpp:46:10:   required from here
../src/rapidxml_print.hpp:205:80: warning: unused parameter â€˜flagsâ€™ [-Wunused-parameter]
         inline OutIt print_attributes(OutIt out, const xml_node<Ch> *node, int flags)
                                                                                ^~~~~
In file included from ../src/amal3.cpp:8:0:
../src/CVS_DataRecorder.cpp: In member function â€˜cv::VideoWriter CVS_DataRecorder::InitializeDataRecorder(const cv::Mat&, tm)â€™:
../src/CVS_DataRecorder.cpp:216:1: warning: control reaches end of non-void function [-Wreturn-type]
 }
 ^
In file included from /usr/include/c++/7/algorithm:62:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/base.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:54,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Frame_Refiner.h:3,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_algo.h: In function â€˜_RandomAccessIterator std::__find_if(_RandomAccessIterator, _RandomAccessIterator, _Predicate, std::random_access_iterator_tag) [with _RandomAccessIterator = __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >; _Predicate = __gnu_cxx::__ops::_Iter_pred<CVS_Bed_Detector::GetBed_improved(std::vector<Bed_Info>, const cv::Mat&, const CVS_3D_Projector&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, Vector4, float, bool, bool)::<lambda(const Bed_Info&)> >]â€™:
/usr/include/c++/7/bits/stl_algo.h:112:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
     __find_if(_RandomAccessIterator __first, _RandomAccessIterator __last,
     ^~~~~~~~~
/usr/include/c++/7/bits/stl_algo.h:112:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/bits/stl_algobase.h:71:0,
                 from /usr/include/c++/7/bits/char_traits.h:39,
                 from /usr/include/c++/7/string:40,
                 from ../src/heartbeat.h:5,
                 from ../src/heartbeat.cpp:1,
                 from ../src/amal3.cpp:2:
/usr/include/c++/7/bits/predefined_ops.h: In function â€˜bool __gnu_cxx::__ops::_Iter_pred<_Predicate>::operator()(_Iterator) [with _Iterator = __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >; _Predicate = CVS_Bed_Detector::MarkExtraBedsDoubtful(std::vector<Bed_Info>)::<lambda(Bed_Info)>]â€™:
/usr/include/c++/7/bits/predefined_ops.h:282:2: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
  operator()(_Iterator __it)
  ^~~~~~~~
/usr/include/c++/7/bits/predefined_ops.h: In function â€˜bool __gnu_cxx::__ops::_Iter_pred<_Predicate>::operator()(_Iterator) [with _Iterator = __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >; _Predicate = CVS_Bed_Detector::MarkExtraBedsDoubtful(std::vector<Bed_Info>)::<lambda(Bed_Info)>]â€™:
/usr/include/c++/7/bits/predefined_ops.h:282:2: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/queue:62:0,
                 from ../src/CVS_Frame_Refiner.h:2,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_heap.h: In function â€˜void std::__adjust_heap(_RandomAccessIterator, _Distance, _Distance, _Tp, _Compare) [with _RandomAccessIterator = __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >; _Distance = int; _Tp = Bed_Info; _Compare = __gnu_cxx::__ops::_Iter_comp_iter<CVS_Bed_Detector::MarkExtraBedsDoubtful(std::vector<Bed_Info>)::<lambda(const Bed_Info&, const Bed_Info&)> >]â€™:
/usr/include/c++/7/bits/stl_heap.h:214:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
     __adjust_heap(_RandomAccessIterator __first, _Distance __holeIndex,
     ^~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_heap.h: In function â€˜void std::__make_heap(_RandomAccessIterator, _RandomAccessIterator, _Compare&) [with _RandomAccessIterator = __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >; _Compare = __gnu_cxx::__ops::_Iter_comp_iter<CVS_Bed_Detector::MarkExtraBedsDoubtful(std::vector<Bed_Info>)::<lambda(const Bed_Info&, const Bed_Info&)> >]â€™:
/usr/include/c++/7/bits/stl_heap.h:326:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
     __make_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
     ^~~~~~~~~~~
/usr/include/c++/7/bits/stl_heap.h:326:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
/usr/include/c++/7/bits/stl_heap.h: In function â€˜void std::__pop_heap(_RandomAccessIterator, _RandomAccessIterator, _RandomAccessIterator, _Compare&) [with _RandomAccessIterator = __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >; _Compare = __gnu_cxx::__ops::_Iter_comp_iter<CVS_Bed_Detector::MarkExtraBedsDoubtful(std::vector<Bed_Info>)::<lambda(const Bed_Info&, const Bed_Info&)> >]â€™:
/usr/include/c++/7/bits/stl_heap.h:243:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
     __pop_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
     ^~~~~~~~~~
/usr/include/c++/7/bits/stl_heap.h:243:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
/usr/include/c++/7/bits/stl_heap.h:243:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/algorithm:62:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/base.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:54,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Frame_Refiner.h:3,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_algo.h: In function â€˜void std::__unguarded_linear_insert(_RandomAccessIterator, _Compare) [with _RandomAccessIterator = __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >; _Compare = __gnu_cxx::__ops::_Val_comp_iter<CVS_Bed_Detector::MarkExtraBedsDoubtful(std::vector<Bed_Info>)::<lambda(const Bed_Info&, const Bed_Info&)> >]â€™:
/usr/include/c++/7/bits/stl_algo.h:1821:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
     __unguarded_linear_insert(_RandomAccessIterator __last,
     ^~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_algo.h: In function â€˜void std::__insertion_sort(_RandomAccessIterator, _RandomAccessIterator, _Compare) [with _RandomAccessIterator = __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >; _Compare = __gnu_cxx::__ops::_Iter_comp_iter<CVS_Bed_Detector::MarkExtraBedsDoubtful(std::vector<Bed_Info>)::<lambda(const Bed_Info&, const Bed_Info&)> >]â€™:
/usr/include/c++/7/bits/stl_algo.h:1840:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
     __insertion_sort(_RandomAccessIterator __first,
     ^~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_algo.h:1840:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/vector:69:0,
                 from /usr/include/c++/7/queue:61,
                 from ../src/CVS_Frame_Refiner.h:2,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/vector.tcc: In member function â€˜std::vector<_Tp, _Alloc>::iterator std::vector<_Tp, _Alloc>::_M_erase(std::vector<_Tp, _Alloc>::iterator, std::vector<_Tp, _Alloc>::iterator) [with _Tp = Bed_Info; _Alloc = std::allocator<Bed_Info>]â€™:
/usr/include/c++/7/bits/vector.tcc:165:5: note: parameter passing for argument of type â€˜std::vector<Bed_Info>::iterator {aka __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >}â€™ changed in GCC 7.1
     vector<_Tp, _Alloc>::
     ^~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc:165:5: note: parameter passing for argument of type â€˜std::vector<Bed_Info>::iterator {aka __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >}â€™ changed in GCC 7.1
/usr/include/c++/7/bits/vector.tcc: In member function â€˜void std::vector<_Tp, _Alloc>::_M_realloc_insert(std::vector<_Tp, _Alloc>::iterator, _Args&& ...) [with _Args = {const Bed_Info&}; _Tp = Bed_Info; _Alloc = std::allocator<Bed_Info>]â€™:
/usr/include/c++/7/bits/vector.tcc:394:7: note: parameter passing for argument of type â€˜std::vector<Bed_Info>::iterator {aka __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >}â€™ changed in GCC 7.1
       vector<_Tp, _Alloc>::
       ^~~~~~~~~~~~~~~~~~~
In file included from /usr/include/c++/7/vector:64:0,
                 from /usr/include/c++/7/queue:61,
                 from ../src/CVS_Frame_Refiner.h:2,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_vector.h: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::GetOptimisedBedInfoList(const CVS_3D_Projector&, const cv::Mat&, const cv::Mat&, const cv::Mat&, std::vector<cv::Rect_<int> >, float, Vector4, bool&)â€™:
/usr/include/c++/7/bits/stl_vector.h:948:21: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
    _M_realloc_insert(end(), __x);
    ~~~~~~~~~~~~~~~~~^~~~~~~~~~~~
In file included from /usr/include/c++/7/vector:69:0,
                 from /usr/include/c++/7/queue:61,
                 from ../src/CVS_Frame_Refiner.h:2,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/vector.tcc: In member function â€˜std::vector<_Tp, _Alloc>::iterator std::vector<_Tp, _Alloc>::_M_erase(std::vector<_Tp, _Alloc>::iterator) [with _Tp = Bed_Info; _Alloc = std::allocator<Bed_Info>]â€™:
/usr/include/c++/7/bits/vector.tcc:153:5: note: parameter passing for argument of type â€˜std::vector<Bed_Info>::iterator {aka __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >}â€™ changed in GCC 7.1
     vector<_Tp, _Alloc>::
     ^~~~~~~~~~~~~~~~~~~
In file included from /usr/include/c++/7/vector:64:0,
                 from /usr/include/c++/7/queue:61,
                 from ../src/CVS_Frame_Refiner.h:2,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_vector.h: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::RemoveNonExistingBeds(std::vector<Bed_Info>, CVS_ID_Assigner&, bool&)â€™:
/usr/include/c++/7/bits/stl_vector.h:1180:58: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
       { return _M_erase(begin() + (__position - cbegin())); }
                                                          ^
/usr/include/c++/7/bits/stl_vector.h: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::RemoveOverlappedBeds(std::vector<Bed_Info>, CVS_ID_Assigner&, bool&)â€™:
/usr/include/c++/7/bits/stl_vector.h:1180:58: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
       { return _M_erase(begin() + (__position - cbegin())); }
                                                          ^
/usr/include/c++/7/bits/stl_vector.h:1180:58: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
       { return _M_erase(begin() + (__position - cbegin())); }
                                                          ^
/usr/include/c++/7/bits/stl_vector.h: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::RemoveBedsWithAbnormalHeight(std::vector<Bed_Info>, CVS_ID_Assigner&, bool&)â€™:
/usr/include/c++/7/bits/stl_vector.h:1180:58: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
       { return _M_erase(begin() + (__position - cbegin())); }
                                                          ^
In file included from /usr/include/c++/7/vector:69:0,
                 from /usr/include/c++/7/queue:61,
                 from ../src/CVS_Frame_Refiner.h:2,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/vector.tcc: In member function â€˜void std::vector<_Tp, _Alloc>::_M_realloc_insert(std::vector<_Tp, _Alloc>::iterator, _Args&& ...) [with _Args = {Bed_Info}; _Tp = Bed_Info; _Alloc = std::allocator<Bed_Info>]â€™:
/usr/include/c++/7/bits/vector.tcc:394:7: note: parameter passing for argument of type â€˜std::vector<Bed_Info>::iterator {aka __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >}â€™ changed in GCC 7.1
       vector<_Tp, _Alloc>::
       ^~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::doHungarianAlg(const std::vector<Bed_Info>&, std::vector<Bed_Info>, CVS_ID_Assigner&)â€™:
/usr/include/c++/7/bits/vector.tcc:105:21: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
    _M_realloc_insert(end(), std::forward<_Args>(__args)...);
    ~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
In file included from /usr/include/c++/7/algorithm:62:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/base.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:54,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Frame_Refiner.h:3,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_algo.h: In member function â€˜Bed_Frame CVS_Bed_Detector::GetBed_improved(std::vector<Bed_Info>, const cv::Mat&, const CVS_3D_Projector&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, Vector4, float, bool, bool)â€™:
/usr/include/c++/7/bits/stl_algo.h:162:43: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
          std::__iterator_category(__first));
                                           ^
In file included from /usr/include/c++/7/vector:64:0,
                 from /usr/include/c++/7/queue:61,
                 from ../src/CVS_Frame_Refiner.h:2,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
In file included from /usr/include/c++/7/vector:69:0,
                 from /usr/include/c++/7/queue:61,
                 from ../src/CVS_Frame_Refiner.h:2,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/vector.tcc: In member function â€˜void std::vector<_Tp, _Alloc>::_M_range_insert(std::vector<_Tp, _Alloc>::iterator, _ForwardIterator, _ForwardIterator, std::forward_iterator_tag) [with _ForwardIterator = __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >; _Tp = Bed_Info; _Alloc = std::allocator<Bed_Info>]â€™:
/usr/include/c++/7/bits/vector.tcc:630:7: note: parameter passing for argument of type â€˜std::vector<Bed_Info>::iterator {aka __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >}â€™ changed in GCC 7.1
       vector<_Tp, _Alloc>::
       ^~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc:630:7: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
/usr/include/c++/7/bits/vector.tcc:630:7: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/algorithm:62:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/base.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:54,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Frame_Refiner.h:3,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_algo.h: In function â€˜void std::__introsort_loop(_RandomAccessIterator, _RandomAccessIterator, _Size, _Compare) [with _RandomAccessIterator = __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >; _Size = int; _Compare = __gnu_cxx::__ops::_Iter_comp_iter<CVS_Bed_Detector::MarkExtraBedsDoubtful(std::vector<Bed_Info>)::<lambda(const Bed_Info&, const Bed_Info&)> >]â€™:
/usr/include/c++/7/bits/stl_algo.h:1940:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
     __introsort_loop(_RandomAccessIterator __first,
     ^~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_algo.h:1940:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/queue:62:0,
                 from ../src/CVS_Frame_Refiner.h:2,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_heap.h:408:19: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
    std::__pop_heap(__first, __last, __last, __comp);
    ~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
In file included from /usr/include/c++/7/algorithm:62:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/base.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:54,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Frame_Refiner.h:3,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_algo.h:1954:25: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
    std::__introsort_loop(__cut, __last, __depth_limit, __comp);
    ~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_algo.h:1672:23: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
       std::__make_heap(__first, __middle, __comp);
       ~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~
In file included from /usr/include/c++/7/vector:64:0,
                 from /usr/include/c++/7/queue:61,
                 from ../src/CVS_Frame_Refiner.h:2,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_vector.h: In static member function â€˜static std::vector<Bed_Info> CVS_Bed_Detector::MarkExtraBedsDoubtful(std::vector<Bed_Info>)â€™:
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
In file included from /usr/include/c++/7/algorithm:62:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/base.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:54,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Frame_Refiner.h:3,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_algo.h:1968:25: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
    std::__introsort_loop(__first, __last,
    ~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~
     std::__lg(__last - __first) * 2,
     ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
     __comp);
     ~~~~~~~              
/usr/include/c++/7/bits/stl_algo.h:1885:25: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
    std::__insertion_sort(__first, __first + int(_S_threshold), __comp);
    ~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_algo.h:1890:23: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
  std::__insertion_sort(__first, __last, __comp);
  ~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~
In file included from /usr/include/c++/7/vector:64:0,
                 from /usr/include/c++/7/queue:61,
                 from ../src/CVS_Frame_Refiner.h:2,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_vector.h:1411:19: note: parameter passing for argument of type â€˜std::vector<Bed_Info>::iterator {aka __gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >}â€™ changed in GCC 7.1
    _M_range_insert(__pos, __first, __last,
    ~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~
      std::__iterator_category(__first));
      ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_vector.h:1411:19: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/algorithm:62:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/base.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:54,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Frame_Refiner.h:3,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_algo.h: In member function â€˜Bed_Frame CVS_Bed_Detector::GetBed_improved(std::vector<Bed_Info>, const cv::Mat&, const CVS_3D_Projector&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, const cv::Mat&, Vector4, float, bool, bool, cv::Mat&)â€™:
/usr/include/c++/7/bits/stl_algo.h:162:43: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
          std::__iterator_category(__first));
                                           ^
In file included from /usr/include/c++/7/vector:64:0,
                 from /usr/include/c++/7/queue:61,
                 from ../src/CVS_Frame_Refiner.h:2,
                 from ../src/CVS_Frame_Refiner.cpp:1,
                 from ../src/amal3.cpp:3:
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Bed_Info*, std::vector<Bed_Info> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
g++ -isystem /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include -isystem /home/ubuntu/VirtuSense/json-develop/include -isystem /usr/include/c++/7 -isystem /usr/include -isystem /home/ubuntu/VirtuSense/alert_dependencies/OpenNI-Linux-Arm-2.3/Include -O3 -pedantic -Wall -Wextra -fmessage-length=0 -Wstrict-aliasing=2 -pthread -std=c++1z -c -o amal4.o ../src/amal4.cpp
In file included from ../src/CVS_Calibration.cpp:2:0,
                 from ../src/amal4.cpp:4:
../src/cvui.h:1335:0: warning: ignoring #pragma _CVUI_COMPILE_MESSAGE  [-Wunknown-pragmas]
  #pragma _CVUI_COMPILE_MESSAGE(_CVUI_NO_IMPLEMENTATION_NOTICE)
 
In file included from ../src/amal4.cpp:1:0:
../src/CVS_Fore_Tracker.cpp: In member function â€˜void CVS_Fore_Tracker::Update(const cv::Mat&, const cv::Mat&, const Shadow_Mats&, const Projected3D&, const Space3D&, const Furniture_Frame&, std::chrono::milliseconds)â€™:
../src/CVS_Fore_Tracker.cpp:132:6: warning: unused variable â€˜N_dropped_trackerâ€™ [-Wunused-variable]
  int N_dropped_tracker = recently_dropped_tracker_list.size();//  for debug
      ^~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In member function â€˜virtual void CVS_Fore_Tracker::UpdateTrackerList(const cv::Mat&, const cv::Mat&, const Shadow_Mats&, const Projected3D&, const Furniture_Frame&)::CPar_GetForeList::operator()(const cv::Range&) constâ€™:
../src/CVS_Fore_Tracker.cpp:305:12: warning: unused variable â€˜shadowAreaâ€™ [-Wunused-variable]
     double shadowArea = contourArea(contours.at(i));
            ^~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In member function â€˜void CVS_Fore_Tracker::UpdateTrackerList(const cv::Mat&, const cv::Mat&, const Shadow_Mats&, const Projected3D&, const Furniture_Frame&)â€™:
../src/CVS_Fore_Tracker.cpp:375:72: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mat Mask_fore_higher_topview = (ShadowMats.mat_distance2floor_topview > 20 & ShadowMats.mat_distance2floor_topview < 200);
                                  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~
../src/CVS_Fore_Tracker.cpp:392:22: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
  if (contours.size() > N_tracking_limit)
      ~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In member function â€˜void CVS_Fore_Tracker::UpdateTrackerList_non_parallel(const cv::Mat&, const cv::Mat&, const Shadow_Mats&, const Projected3D&, const Furniture_Frame&)â€™:
../src/CVS_Fore_Tracker.cpp:428:72: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mat Mask_fore_higher_topview = (ShadowMats.mat_distance2floor_topview > 20 & ShadowMats.mat_distance2floor_topview < 200);
                                  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~
../src/CVS_Fore_Tracker.cpp:434:83: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mat Mask_fore_higherThanSitting_topview = (ShadowMats.mat_distance2floor_topview > sittingHeightTH_max & ShadowMats.mat_distance2floor_topview < 200);
                                             ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:442:22: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
  if (contours.size() > N_tracking_limit)
      ~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:414:220: warning: unused parameter â€˜furniture_Frameâ€™ [-Wunused-parameter]
 void CVS_Fore_Tracker::UpdateTrackerList_non_parallel(const Mat &fore_mask_current, const Mat &topview_tray_candidate_mask, const Shadow_Mats &ShadowMats, const Projected3D &projected3D_on_floor, const Furniture_Frame &furniture_Frame)
                                                                                                                                                                                                                            ^~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In member function â€˜virtual void CVS_Fore_Tracker::UpdateTrackerList_half_parallel(const cv::Mat&, const cv::Mat&, const Shadow_Mats&, const Projected3D&, const Furniture_Frame&)::CPar_GetForeList::operator()(const cv::Range&) constâ€™:
../src/CVS_Fore_Tracker.cpp:516:12: warning: unused variable â€˜shadowAreaâ€™ [-Wunused-variable]
     double shadowArea = contourArea(contours.at(i));
            ^~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In member function â€˜void CVS_Fore_Tracker::UpdateTrackerList_half_parallel(const cv::Mat&, const cv::Mat&, const Shadow_Mats&, const Projected3D&, const Furniture_Frame&)â€™:
../src/CVS_Fore_Tracker.cpp:587:72: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mat Mask_fore_higher_topview = (ShadowMats.mat_distance2floor_topview > 20 & ShadowMats.mat_distance2floor_topview < 200);
                                  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~
../src/CVS_Fore_Tracker.cpp:593:83: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  Mat Mask_fore_higherThanSitting_topview = (ShadowMats.mat_distance2floor_topview > sittingHeightTH_max & ShadowMats.mat_distance2floor_topview < 200);
                                             ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:601:22: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
  if (contours.size() > N_tracking_limit)
      ~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:464:221: warning: unused parameter â€˜furniture_Frameâ€™ [-Wunused-parameter]
 void CVS_Fore_Tracker::UpdateTrackerList_half_parallel(const Mat &fore_mask_current, const Mat &topview_tray_candidate_mask, const Shadow_Mats &ShadowMats, const Projected3D &projected3D_on_floor, const Furniture_Frame &furniture_Frame)
                                                                                                                                                                                                                             ^~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In static member function â€˜static cv::Mat CVS_Fore_Tracker::UpdateTraceImage(const cv::Mat&, const std::vector<cv::Scalar_<double> >&, const std::vector<SingleTracker>&)â€™:
../src/CVS_Fore_Tracker.cpp:630:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < tracker_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In static member function â€˜static std::vector<SingleTracker> CVS_Fore_Tracker::doHungarianAlg(const std::vector<ForeInfo>&, std::vector<SingleTracker>&, CVS_ID_Assigner&, double, std::chrono::milliseconds)â€™:
../src/CVS_Fore_Tracker.cpp:691:42: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
     if (dis < disTH || dis < disTH * 1.5 && ratio_overlap > 0 || ratio_overlap > blobTrackingRatioOverlap_TH) //
                        ~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:785:22: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
    for (int i = 0; i < candidateList_left.size(); i++)
                    ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:677:8: warning: variable â€˜foundMathingâ€™ set but not used [-Wunused-but-set-variable]
   bool foundMathing = false;
        ^~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In member function â€˜void CVS_Fore_Tracker::ClearExpiredTrackers()â€™:
../src/CVS_Fore_Tracker.cpp:842:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < tracker_list_expired.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In member function â€˜void CVS_Fore_Tracker::ClearExpiredDroppedTrackers()â€™:
../src/CVS_Fore_Tracker.cpp:865:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < recently_dropped_tracker_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In member function â€˜void CVS_Fore_Tracker::MergeTrakcers(double)â€™:
../src/CVS_Fore_Tracker.cpp:886:47: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   while (tracker_list.size() > 1 && iteration < tracker_list.size()-1)
                                     ~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:889:30: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
    for (int i = iteration; i < tracker_list.size(); i++)
                            ~~^~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In member function â€˜void CVS_Fore_Tracker::UpdateTrackerStatus(const cv::Mat&, const Space3D&, const Furniture_Frame&)â€™:
../src/CVS_Fore_Tracker.cpp:950:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < tracker_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:988:23: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
     for (int j = 0; j < furniture_Frame.bed_Frame.Bed_list.size(); j++)
                     ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1024:105: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
          || abs(dis2midBed_longAxis_high) < (double)bedInfo.Rect_bed.size.width * outRatioTH_mediumRisk && abs(dis2midBed_shortAxis) < (double)bedInfo.Rect_bed.size.height * isInBed_ratio_th_height
             ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
In file included from ../src/amal4.cpp:1:0:
../src/CVS_Fore_Tracker.cpp:1032:103: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
          || abs(dis2midBed_longAxis_high) < (double)bedInfo.Rect_bed.size.width * outRatioTH_highRisk && abs(dis2midBed_shortAxis) < (double)bedInfo.Rect_bed.size.height * isInBed_ratio_th_height
             ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1050:143: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
      isInBedRelaxed = isInBedRelaxed || (abs(dis2midBed_longAxis) < (double)bedInfo.Rect_bed.size.width * initialLocationInbedRatio_th_width) && (abs(dis2midBed_shortAxis) < (double)bedInfo.Rect_bed.size.height * 0.5 || ratio2bedTop < 0.3);
                                         ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1051:161: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
      isInBedMoreRelaxed = isInBedMoreRelaxed || (abs(dis2midBed_longAxis) < (double)bedInfo.Rect_bed.size.width * initialLocationInbedRatio_lowHeight_th_width) && (abs(dis2midBed_shortAxis) < (double)bedInfo.Rect_bed.size.height * 0.5 || ratio2bedTop < 0.3);
                                                 ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1074:85: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
      isSittingInBed = isSittingInBed || !tracker_list[i].isCompletelyOutsideBed_pre && isUp;
                                         ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~
../src/CVS_Fore_Tracker.cpp:1133:25: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
       for (int k = 0; k <furniture_Frame.tray_Frame.list.size(); k++)
                       ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1149:24: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
      for (int m = 0; m < tracker_else.size(); m++)
                      ~~^~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1238:66: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
     isAlertActive_current = tracker_list[i].inBedTimer.isRunning && tracker_list[i].inBedTimer.elapsedTime > milliseconds(tracker_list[i].inBedTimeTH_ms) || (tracker_list[i].initialLocation == SingleTracker::EInitialLocation::inInnerBed && tracker_list[i].isSittingInBed);
../src/CVS_Fore_Tracker.cpp:1287:69: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
     tracker_list[i].inBedTimeTH_ms = (tracker_list[i].isAlertActive && tracker_list[i].isPatient || tracker_list[i].initialLocation == SingleTracker::EInitialLocation::inInnerBed)? tracker_list[i].inBedTimeTH_ms_short : tracker_list[i].inBedTimeTH_ms;
../src/CVS_Fore_Tracker.cpp:1354:79: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
      tracker_list[i].initialLocation = ((isInBedRelaxed || isInBedMoreRelaxed && tracker_list[i].averageMaxHeight < sittingHeightTH_max) /*&& (tracker_list[i].ratioWithinBedCylinder > inBedRatioWithinBedCylinder_th || tracker_list[i].ratioWithinBedCylinder < 0)*/) ? (isInBed ? SingleTracker::EInitialLocation::inInnerBed : SingleTracker::EInitialLocation::inBed) : SingleTracker::EInitialLocation::outBed;
                                                            ~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1364:127: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
     if ((isInBedRelaxed && tracker_list[i].averageMaxHeight < sittingHeightTH_max) || !tracker_list[i].isCompletelyOutsideBed && (tracker_list[i].isInBed || tracker_list[i].isPatient || tracker_list[i].isAlertActive))
                                                                                       ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1382:99: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
     tracker_list[i].isPatient = tracker_list[i].isPatient || tracker_list[i].inBedTimer.isRunning && tracker_list[i].inBedTimer.elapsedTime > milliseconds(tracker_list[i].inBedTimeTH_to_become_patient_ms);
In file included from ../src/amal4.cpp:1:0:
../src/CVS_Fore_Tracker.cpp:978:9: warning: variable â€˜bed_heightâ€™ set but not used [-Wunused-but-set-variable]
     int bed_height = -1;
         ^~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:985:12: warning: unused variable â€˜distance2BedCenterMinâ€™ [-Wunused-variable]
     double distance2BedCenterMin = -1;
            ^~~~~~~~~~~~~~~~~~~~~
In file included from ../src/amal4.cpp:1:0:
../src/CVS_Fore_Tracker.cpp:1186:12: warning: unused variable â€˜inChairOrientationâ€™ [-Wunused-variable]
     double inChairOrientation = 0;
            ^~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1187:12: warning: unused variable â€˜inChairLeaningOrientationâ€™ [-Wunused-variable]
     double inChairLeaningOrientation;
            ^~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In static member function â€˜static cv::Mat CVS_Fore_Tracker::PlotFurnitures(const cv::Mat&, const Furniture_Frame&)â€™:
../src/CVS_Fore_Tracker.cpp:1512:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < furniture_Frame.bed_Frame.Bed_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1527:8: warning: unused variable â€˜radiusâ€™ [-Wunused-variable]
    int radius = 10;
        ^~~~~~
../src/CVS_Fore_Tracker.cpp:1551:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < furniture_Frame.chair_Frame.list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1560:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < furniture_Frame.tray_Frame.list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In static member function â€˜static cv::Mat CVS_Fore_Tracker::PlotForeContours(const cv::Mat&, const std::vector<cv::Scalar_<double> >&, const std::vector<SingleTracker>&)â€™:
../src/CVS_Fore_Tracker.cpp:1574:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < tracker_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In static member function â€˜static cv::Mat CVS_Fore_Tracker::PlotConvexHull(const cv::Mat&, const cv::Mat&, cv::Scalar)â€™:
../src/CVS_Fore_Tracker.cpp:1614:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < contours.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In static member function â€˜static cv::Mat CVS_Fore_Tracker::PlotAboveChairCenter(const cv::Mat&, const cv::Mat&, const std::vector<SingleTracker>&)â€™:
../src/CVS_Fore_Tracker.cpp:1629:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < tracker_lst.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In static member function â€˜static cv::Mat CVS_Fore_Tracker::GetTopviewMaskHighInBed(const cv::Mat&, const std::vector<Bed_Info>&, double)â€™:
../src/CVS_Fore_Tracker.cpp:1741:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < Bed_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1753:48: warning: suggest parentheses around comparison in operand of â€˜|â€™ [-Wparentheses]
    mask = mask | (topviewHeightMap & mask_bed) > Bed_list[i].Median_height + ammountAboveBed_cm;
                  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In static member function â€˜static double CVS_Fore_Tracker::GetInBedCylinderRatio(const SingleTracker&, const Space3D&, const std::vector<Bed_Info>&)â€™:
../src/CVS_Fore_Tracker.cpp:1777:38: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
   Mat mask_withinBedRegion = dis_mat < bed.Rect_bed.size.width * 0.7 * R_DownSample_realworld & dis_mat2 < bed.Rect_bed.size.width * 0.55 *R_DownSample_realworld & tracker.mask;
                              ~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1782:39: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
   Mat OutBedCylinderRegion = (dis_mat < bed.Rect_bed.size.width * R_DownSample_realworld & tracker.mask) - mask_withinBedRegion;
                               ~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1790:11: warning: unused variable â€˜area_allâ€™ [-Wunused-variable]
    double area_all = area_in + area_out;
           ^~~~~~~~
../src/CVS_Fore_Tracker.cpp:1772:11: warning: variable â€˜Vâ€™ set but not used [-Wunused-but-set-variable]
   Point3f V = begin - end;
           ^
../src/CVS_Fore_Tracker.cpp: In static member function â€˜static bool CVS_Fore_Tracker::GetIfSceneStaticOutsideBed(const std::vector<Bed_Info>&, const cv::Mat&, double)â€™:
../src/CVS_Fore_Tracker.cpp:1808:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < Bed_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp: In static member function â€˜static void CVS_Fore_Tracker::GetCurrentForeList(const std::vector<std::vector<cv::Point_<int> > >&, const cv::Mat&, const Projected3D&, const Shadow_Mats&, Fore_Tracking_Frame&)â€™:
../src/CVS_Fore_Tracker.cpp:1820:19: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
  for (int i = 0; i<contours.size(); i++)
                  ~^~~~~~~~~~~~~~~~
../src/CVS_Fore_Tracker.cpp:1849:10: warning: unused variable â€˜shadowAreaâ€™ [-Wunused-variable]
   double shadowArea = contourArea(contours.at(i));
          ^~~~~~~~~~
In file included from ../src/amal4.cpp:2:0:
../src/CVS_Settings.cpp: At global scope:
../src/CVS_Settings.cpp:432:46: warning: extra â€˜;â€™ [-Wpedantic]
 BedDetectorSettings::~BedDetectorSettings(){};
                                              ^
../src/CVS_Settings.cpp:443:50: warning: extra â€˜;â€™ [-Wpedantic]
 BG_SubtractorSettings::~BG_SubtractorSettings(){};
                                                  ^
../src/CVS_Settings.cpp:452:50: warning: extra â€˜;â€™ [-Wpedantic]
 FloorDetectorSettings::~FloorDetectorSettings(){};
                                                  ^
../src/CVS_Settings.cpp:464:50: warning: extra â€˜;â€™ [-Wpedantic]
 FloorSmootherSettings::~FloorSmootherSettings(){};
                                                  ^
../src/CVS_Settings.cpp:514:46: warning: extra â€˜;â€™ [-Wpedantic]
 ForeTrackerSettings::~ForeTrackerSettings(){};
                                              ^
../src/CVS_Settings.cpp: In constructor â€˜FrameAccumulatorSettings::FrameAccumulatorSettings(const XmlNodeLayers&)â€™:
../src/CVS_Settings.cpp:520:7: warning: variable â€˜setting_nodeâ€™ set but not used [-Wunused-but-set-variable]
  auto setting_node = traverse (x, "FrameAccumulatorSettings");
       ^~~~~~~~~~~~
../src/CVS_Settings.cpp: At global scope:
../src/CVS_Settings.cpp:523:56: warning: extra â€˜;â€™ [-Wpedantic]
 FrameAccumulatorSettings::~FrameAccumulatorSettings(){};
                                                        ^
../src/CVS_Settings.cpp:533:42: warning: extra â€˜;â€™ [-Wpedantic]
 LogWriterSettings::~LogWriterSettings(){};
                                          ^
../src/CVS_Settings.cpp:543:46: warning: extra â€˜;â€™ [-Wpedantic]
 ReviewVideoSettings::~ReviewVideoSettings(){};
                                              ^
../src/CVS_Settings.cpp:554:64: warning: extra â€˜;â€™ [-Wpedantic]
 DashCamVideoRecorderSettings::~DashCamVideoRecorderSettings(){};
                                                                ^
../src/CVS_Settings.cpp:565:54: warning: extra â€˜;â€™ [-Wpedantic]
 RawDataRecorderSettings::~RawDataRecorderSettings(){};
                                                      ^
../src/CVS_Settings.cpp:574:66: warning: extra â€˜;â€™ [-Wpedantic]
 RawDataRecorder_Clip_Settings::~RawDataRecorder_Clip_Settings(){};
                                                                  ^
../src/CVS_Settings.cpp:584:48: warning: extra â€˜;â€™ [-Wpedantic]
 DataRecorderSettings::~DataRecorderSettings(){};
                                                ^
../src/CVS_Settings.cpp:607:50: warning: extra â€˜;â€™ [-Wpedantic]
 SingleTrackerSettings::~SingleTrackerSettings(){};
                                                  ^
../src/CVS_Settings.cpp:630:50: warning: extra â€˜;â€™ [-Wpedantic]
 Wall_DetectorSettings::~Wall_DetectorSettings(){};
                                                  ^
../src/CVS_Settings.cpp:641:46: warning: extra â€˜;â€™ [-Wpedantic]
 CalibrationSettings::~CalibrationSettings(){};
                                              ^
../src/CVS_Settings.cpp:652:2: warning: extra â€˜;â€™ [-Wpedantic]
 };
  ^
../src/CVS_Settings.cpp:654:58: warning: extra â€˜;â€™ [-Wpedantic]
 Alert2S3_UploaderSettings::~Alert2S3_UploaderSettings(){};
                                                          ^
../src/CVS_Settings.cpp:663:2: warning: extra â€˜;â€™ [-Wpedantic]
 };
  ^
../src/CVS_Settings.cpp:664:58: warning: extra â€˜;â€™ [-Wpedantic]
 AlertCurlUploaderSettings::~AlertCurlUploaderSettings(){};
                                                          ^
../src/CVS_Settings.cpp:694:2: warning: extra â€˜;â€™ [-Wpedantic]
 };
  ^
../src/CVS_Settings.cpp:695:46: warning: extra â€˜;â€™ [-Wpedantic]
 AudioPlayerSettings::~AudioPlayerSettings(){};
                                              ^
../src/CVS_Settings.cpp:703:2: warning: extra â€˜;â€™ [-Wpedantic]
 };
  ^
../src/CVS_Settings.cpp:704:63: warning: extra â€˜;â€™ [-Wpedantic]
 ViolentRiskDetectorSettings:: ~ViolentRiskDetectorSettings(){};
                                                               ^
../src/CVS_Settings.cpp:721:2: warning: extra â€˜;â€™ [-Wpedantic]
 };
  ^
../src/CVS_Settings.cpp:736:2: warning: extra â€˜;â€™ [-Wpedantic]
 };
  ^
../src/CVS_Settings.cpp:737:38: warning: extra â€˜;â€™ [-Wpedantic]
 DynamicSettings::~DynamicSettings(){};
                                      ^
In file included from ../src/amal4.cpp:3:0:
../src/CVS_Floor_Detector.cpp: In member function â€˜cv::Mat CVS_Floor_Detector::GetFakeFloorDepthMat(const cv::Mat&)â€™:
../src/CVS_Floor_Detector.cpp:108:26: warning: suggest parentheses around comparison in operand of â€˜&â€™ [-Wparentheses]
  cv::Mat mask = depthMat > 0 & depthMat < 250;
                 ~~~~~~~~~^~~
../src/CVS_Floor_Detector.cpp: In member function â€˜void CVS_Floor_Detector::GetFloorPlane_Z_Angle(const std::vector<cv::Point3_<float> >&, cv::Size, const openni::VideoStream&)â€™:
../src/CVS_Floor_Detector.cpp:159:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < points.size(); i++)
                   ~~^~~~~~~~~~~~~~~
../src/CVS_Floor_Detector.cpp: In member function â€˜cv::Mat CVS_Floor_Detector::GetFittedFakeFloorDepthMat(const std::vector<cv::Point3_<float> >&, cv::Size, const openni::VideoStream&)â€™:
../src/CVS_Floor_Detector.cpp:231:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < points.size(); i++)
                   ~~^~~~~~~~~~~~~~~
../src/CVS_Floor_Detector.cpp:248:22: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
    for (int i = 0; i < lines.size(); i++)
                    ~~^~~~~~~~~~~~~~
../src/CVS_Floor_Detector.cpp:227:7: warning: unused variable â€˜col_minâ€™ [-Wunused-variable]
   int col_min = Z_min_meter* 100;
       ^~~~~~~
In file included from ../src/amal4.cpp:4:0:
../src/CVS_Calibration.cpp: In member function â€˜void CVS_Calibration::Update(openni::VideoStream&, openni::VideoFrameRef&)â€™:
../src/CVS_Calibration.cpp:149:93: warning: suggest parentheses around comparison in operand of â€˜|â€™ [-Wparentheses]
   dis2floorFiller.UpdateSimple((threeD_Projector.mat_dis2floor_8bit) | depth_obj.Depth_8bit == 0);
                                                                        ~~~~~~~~~~~~~~~~~~~~~^~~~
In file included from ../src/amal4.cpp:4:0:
../src/CVS_Calibration.cpp: In static member function â€˜static cv::Mat CVS_Calibration::ColorTargetRegionAndFloor(const cv::Mat&, const cv::Mat&, int, double)â€™:
../src/CVS_Calibration.cpp:310:96: warning: unused parameter â€˜distortion_col_shiftâ€™ [-Wunused-parameter]
 cv::Mat CVS_Calibration::ColorTargetRegionAndFloor(const Mat &Depth, const Mat &floorMask, int distortion_col_shift, double ratio_bed_from_view_edge)
                                                                                                ^~~~~~~~~~~~~~~~~~~~
In file included from ../src/amal4.cpp:5:0:
../src/CVS_AlertLogWriter.cpp: In member function â€˜void CVS_AlertLogWriter::Update(const std::vector<Alert>&, std::chrono::milliseconds, tm, Timer, Timer, bool, ERiskLevel)â€™:
../src/CVS_AlertLogWriter.cpp:91:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < alert_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~
In file included from ../src/amal4.cpp:5:0:
../src/CVS_AlertLogWriter.cpp:65:114: warning: unused parameter â€˜blocker_mediumRiskâ€™ [-Wunused-parameter]
 void CVS_AlertLogWriter::Update(const vector<Alert> &alert_list, milliseconds t, struct tm currentWallTime,Timer blocker_mediumRisk, Timer blocker_highRisk, bool blockRedundant, ERiskLevel currentRiskLevel)
                                                                                                                  ^~~~~~~~~~~~~~~~~~
../src/CVS_AlertLogWriter.cpp:65:140: warning: unused parameter â€˜blocker_highRiskâ€™ [-Wunused-parameter]
 void CVS_AlertLogWriter::Update(const vector<Alert> &alert_list, milliseconds t, struct tm currentWallTime,Timer blocker_mediumRisk, Timer blocker_highRisk, bool blockRedundant, ERiskLevel currentRiskLevel)
                                                                                                                                            ^~~~~~~~~~~~~~~~
../src/CVS_AlertLogWriter.cpp:65:163: warning: unused parameter â€˜blockRedundantâ€™ [-Wunused-parameter]
 void CVS_AlertLogWriter::Update(const vector<Alert> &alert_list, milliseconds t, struct tm currentWallTime,Timer blocker_mediumRisk, Timer blocker_highRisk, bool blockRedundant, ERiskLevel currentRiskLevel)
                                                                                                                                                                   ^~~~~~~~~~~~~~
In file included from ../src/amal4.cpp:5:0:
../src/CVS_AlertLogWriter.cpp: In member function â€˜void CVS_AlertLogWriter::Update(const std::vector<EViolentRiskEvent>&)â€™:
../src/CVS_AlertLogWriter.cpp:145:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < violent_event_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_AlertLogWriter.cpp: In member function â€˜std::__cxx11::string CVS_AlertLogWriter::GetAlertInfoString(Alert)â€™:
../src/CVS_AlertLogWriter.cpp:324:22: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0 ; i < alert.alertNote.size(); i++)
                    ~~^~~~~~~~~~~~~~~~~~~~~~~~
In file included from ../src/amal4.cpp:10:0:
../src/CVS_FloorSmoother.cpp: In member function â€˜void CVS_FloorSmoother::Update(Vector4)â€™:
../src/CVS_FloorSmoother.cpp:46:27: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
  if (floor_queue_x.size() > floor_queue_size_limit)
      ~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~
In file included from ../src/amal4.cpp:14:0:
../src/CVS_AlertGenerator.cpp: In member function â€˜void CVS_AlertGenerator::Update(std::vector<SingleTracker>&, const std::vector<SingleTracker>&, cv::Mat, std::chrono::milliseconds, tm, const cv::Mat&, const cv::Mat&, bool, bool, bool, bool)â€™:
../src/CVS_AlertGenerator.cpp:296:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < tracker_list.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~
../src/CVS_AlertGenerator.cpp:375:57: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
     allAlertWithSecondPerson = allAlertWithSecondPerson && tracker_list[i].isNonPatientAdultNearby || secondPersonBlockingTimer.isRunning;
                                ~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_AlertGenerator.cpp:398:58: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
      allAlertWithSecondPerson = allAlertWithSecondPerson && tracker_list[i].isNonPatientAdultNearby || secondPersonBlockingTimer.isRunning;
                                 ~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_AlertGenerator.cpp:1015:27: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
    if (msg_total.length() > lineLimit)
        ~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~
../src/CVS_AlertGenerator.cpp:196:7: warning: variable â€˜gettingOutAlertâ€™ set but not used [-Wunused-but-set-variable]
  bool gettingOutAlert = false;
       ^~~~~~~~~~~~~~~
../src/CVS_AlertGenerator.cpp: In member function â€˜void CVS_AlertGenerator::SentMessage(std::__cxx11::string, std::__cxx11::string, CurlWrapper)â€™:
../src/CVS_AlertGenerator.cpp:1208:45: warning: unused parameter â€˜phoneNumâ€™ [-Wunused-parameter]
 void CVS_AlertGenerator::SentMessage(string phoneNum, string messageContent, CurlWrapper curlWrppr)
                                             ^~~~~~~~
../src/CVS_AlertGenerator.cpp:1208:62: warning: unused parameter â€˜messageContentâ€™ [-Wunused-parameter]
 void CVS_AlertGenerator::SentMessage(string phoneNum, string messageContent, CurlWrapper curlWrppr)
                                                              ^~~~~~~~~~~~~~
../src/CVS_AlertGenerator.cpp:1208:90: warning: unused parameter â€˜curlWrpprâ€™ [-Wunused-parameter]
 void CVS_AlertGenerator::SentMessage(string phoneNum, string messageContent, CurlWrapper curlWrppr)
                                                                                          ^~~~~~~~~
../src/CVS_AlertGenerator.cpp: In lambda function:
../src/CVS_AlertGenerator.cpp:1333:121: warning: suggest parentheses around â€˜&&â€™ within â€˜||â€™ [-Wparentheses]
   return !(!x.isPatient && x.pendingTimer.isRunning && x.averageMaxHeight > standingHeight_min_th && (x.isStableTracked && x.initialLocation == SingleTracker::EInitialLocation::outBed || x.hasStayedLongOutsideBed));
                                                                                                       ~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_AlertGenerator.cpp: In static member function â€˜static bool CVS_AlertGenerator::IsDroppedBlobCloseBy(const std::vector<SingleTracker>&, const SingleTracker&)â€™:
../src/CVS_AlertGenerator.cpp:1378:21: warning: comparison between signed and unsigned integer expressions [-Wsign-compare]
   for (int i = 0; i < droppedBlobsList.size(); i++)
                   ~~^~~~~~~~~~~~~~~~~~~~~~~~~
../src/CVS_AlertGenerator.cpp: In static member function â€˜static bool CVS_AlertGenerator::IsDaytime()â€™:
../src/CVS_AlertGenerator.cpp:1496:1: warning: no return statement in function returning non-void [-Wreturn-type]
 }
 ^
In file included from /usr/include/c++/7/bits/stl_algobase.h:71:0,
                 from /usr/include/c++/7/bits/char_traits.h:39,
                 from /usr/include/c++/7/ios:40,
                 from /usr/include/c++/7/ostream:38,
                 from /usr/include/c++/7/iostream:39,
                 from ../src/CVS_Fore_Tracker.h:3,
                 from ../src/CVS_Fore_Tracker.cpp:1,
                 from ../src/amal4.cpp:1:
/usr/include/c++/7/bits/predefined_ops.h: In function â€˜bool __gnu_cxx::__ops::_Iter_pred<_Predicate>::operator()(_Iterator) [with _Iterator = __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >; _Predicate = CVS_AlertGenerator::GetCandidateDroppedVisitorBlobList(std::vector<SingleTracker>, std::vector<SingleTracker>)::<lambda(const SingleTracker&)>]â€™:
/usr/include/c++/7/bits/predefined_ops.h:282:2: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
  operator()(_Iterator __it)
  ^~~~~~~~
/usr/include/c++/7/bits/predefined_ops.h: In function â€˜bool __gnu_cxx::__ops::_Iter_pred<_Predicate>::operator()(_Iterator) [with _Iterator = __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >; _Predicate = CVS_AlertGenerator::GetNurseBlobList(const std::vector<SingleTracker>&)::<lambda(const SingleTracker&)>]â€™:
/usr/include/c++/7/bits/predefined_ops.h:282:2: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/algorithm:62:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/base.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:54,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Fore_Tracker.h:11,
                 from ../src/CVS_Fore_Tracker.cpp:1,
                 from ../src/amal4.cpp:1:
/usr/include/c++/7/bits/stl_algo.h: In function â€˜void std::__insertion_sort(_RandomAccessIterator, _RandomAccessIterator, _Compare) [with _RandomAccessIterator = __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >; _Compare = __gnu_cxx::__ops::_Iter_comp_iter<CVS_Fore_Tracker::MergeTrakcers(double)::<lambda(const SingleTracker&, const SingleTracker&)> >]â€™:
/usr/include/c++/7/bits/stl_algo.h:1840:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
     __insertion_sort(_RandomAccessIterator __first,
     ^~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_algo.h:1840:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/bits/stl_algo.h:61:0,
                 from /usr/include/c++/7/algorithm:62,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/base.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:54,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Fore_Tracker.h:11,
                 from ../src/CVS_Fore_Tracker.cpp:1,
                 from ../src/amal4.cpp:1:
/usr/include/c++/7/bits/stl_heap.h: In function â€˜void std::__adjust_heap(_RandomAccessIterator, _Distance, _Distance, _Tp, _Compare) [with _RandomAccessIterator = __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >; _Distance = int; _Tp = SingleTracker; _Compare = __gnu_cxx::__ops::_Iter_comp_iter<CVS_Fore_Tracker::MergeTrakcers(double)::<lambda(const SingleTracker&, const SingleTracker&)> >]â€™:
/usr/include/c++/7/bits/stl_heap.h:214:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
     __adjust_heap(_RandomAccessIterator __first, _Distance __holeIndex,
     ^~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_heap.h: In function â€˜void std::__make_heap(_RandomAccessIterator, _RandomAccessIterator, _Compare&) [with _RandomAccessIterator = __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >; _Compare = __gnu_cxx::__ops::_Iter_comp_iter<CVS_Fore_Tracker::MergeTrakcers(double)::<lambda(const SingleTracker&, const SingleTracker&)> >]â€™:
/usr/include/c++/7/bits/stl_heap.h:326:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
     __make_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
     ^~~~~~~~~~~
/usr/include/c++/7/bits/stl_heap.h:326:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
/usr/include/c++/7/bits/stl_heap.h: In function â€˜void std::__pop_heap(_RandomAccessIterator, _RandomAccessIterator, _RandomAccessIterator, _Compare&) [with _RandomAccessIterator = __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >; _Compare = __gnu_cxx::__ops::_Iter_comp_iter<CVS_Fore_Tracker::MergeTrakcers(double)::<lambda(const SingleTracker&, const SingleTracker&)> >]â€™:
/usr/include/c++/7/bits/stl_heap.h:243:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
     __pop_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
     ^~~~~~~~~~
/usr/include/c++/7/bits/stl_heap.h:243:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
/usr/include/c++/7/bits/stl_heap.h:243:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/vector:69:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/types.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:58,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Fore_Tracker.h:11,
                 from ../src/CVS_Fore_Tracker.cpp:1,
                 from ../src/amal4.cpp:1:
/usr/include/c++/7/bits/vector.tcc: In member function â€˜void std::vector<_Tp, _Alloc>::_M_realloc_insert(std::vector<_Tp, _Alloc>::iterator, _Args&& ...) [with _Args = {const ForeInfo&}; _Tp = ForeInfo; _Alloc = std::allocator<ForeInfo>]â€™:
/usr/include/c++/7/bits/vector.tcc:394:7: note: parameter passing for argument of type â€˜std::vector<ForeInfo>::iterator {aka __gnu_cxx::__normal_iterator<ForeInfo*, std::vector<ForeInfo> >}â€™ changed in GCC 7.1
       vector<_Tp, _Alloc>::
       ^~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc: In member function â€˜void std::vector<_Tp, _Alloc>::_M_realloc_insert(std::vector<_Tp, _Alloc>::iterator, _Args&& ...) [with _Args = {const SingleTracker&}; _Tp = SingleTracker; _Alloc = std::allocator<SingleTracker>]â€™:
/usr/include/c++/7/bits/vector.tcc:394:7: note: parameter passing for argument of type â€˜std::vector<SingleTracker>::iterator {aka __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >}â€™ changed in GCC 7.1
/usr/include/c++/7/bits/vector.tcc:394:7: note: parameter passing for argument of type â€˜std::vector<SingleTracker>::iterator {aka __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >}â€™ changed in GCC 7.1
/usr/include/c++/7/bits/vector.tcc: In member function â€˜std::vector<_Tp, _Alloc>::iterator std::vector<_Tp, _Alloc>::_M_erase(std::vector<_Tp, _Alloc>::iterator, std::vector<_Tp, _Alloc>::iterator) [with _Tp = SingleTracker; _Alloc = std::allocator<SingleTracker>]â€™:
/usr/include/c++/7/bits/vector.tcc:165:5: note: parameter passing for argument of type â€˜std::vector<SingleTracker>::iterator {aka __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >}â€™ changed in GCC 7.1
     vector<_Tp, _Alloc>::
     ^~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc:165:5: note: parameter passing for argument of type â€˜std::vector<SingleTracker>::iterator {aka __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >}â€™ changed in GCC 7.1
/usr/include/c++/7/bits/vector.tcc:165:5: note: parameter passing for argument of type â€˜std::vector<SingleTracker>::iterator {aka __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >}â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/vector:64:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/types.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:58,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Fore_Tracker.h:11,
                 from ../src/CVS_Fore_Tracker.cpp:1,
                 from ../src/amal4.cpp:1:
/usr/include/c++/7/bits/stl_vector.h: In member function â€˜void CVS_Fore_Tracker::ClearExpiredTrackers()â€™:
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
/usr/include/c++/7/bits/stl_vector.h:948:21: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
    _M_realloc_insert(end(), __x);
    ~~~~~~~~~~~~~~~~~^~~~~~~~~~~~
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
/usr/include/c++/7/bits/stl_vector.h: In function â€˜void CVS_Fore_Tracker::ClearExpiredDroppedTrackers()â€™:
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
/usr/include/c++/7/bits/stl_vector.h: In member function â€˜bool CVS_AlertGenerator::IsTotalForeAreaTooBig(std::vector<SingleTracker>)â€™:
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
/usr/include/c++/7/bits/stl_vector.h: In member function â€˜bool CVS_AlertGenerator::IsTotalForeAreaTooBigInOneBed(std::vector<SingleTracker>, int)â€™:
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
/usr/include/c++/7/bits/stl_vector.h: In static member function â€˜static std::vector<SingleTracker> CVS_AlertGenerator::GetNurseBlobList(const std::vector<SingleTracker>&)â€™:
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
/usr/include/c++/7/bits/stl_vector.h: In static member function â€˜static std::vector<SingleTracker> CVS_AlertGenerator::GetFreshFarOutsideBedBlobList(std::vector<SingleTracker>)â€™:
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
/usr/include/c++/7/bits/stl_vector.h: In static member function â€˜static std::vector<SingleTracker> CVS_Fore_Tracker::doHungarianAlg(const std::vector<ForeInfo>&, std::vector<SingleTracker>&, CVS_ID_Assigner&, double, std::chrono::milliseconds)â€™:
/usr/include/c++/7/bits/stl_vector.h:948:21: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<ForeInfo*, std::vector<ForeInfo> >â€™ changed in GCC 7.1
    _M_realloc_insert(end(), __x);
    ~~~~~~~~~~~~~~~~~^~~~~~~~~~~~
/usr/include/c++/7/bits/stl_vector.h:948:21: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
    _M_realloc_insert(end(), __x);
    ~~~~~~~~~~~~~~~~~^~~~~~~~~~~~
/usr/include/c++/7/bits/stl_vector.h:948:21: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
    _M_realloc_insert(end(), __x);
    ~~~~~~~~~~~~~~~~~^~~~~~~~~~~~
In file included from /usr/include/c++/7/vector:69:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/types.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:58,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Fore_Tracker.h:11,
                 from ../src/CVS_Fore_Tracker.cpp:1,
                 from ../src/amal4.cpp:1:
/usr/include/c++/7/bits/vector.tcc: In member function â€˜void std::vector<_Tp, _Alloc>::_M_realloc_insert(std::vector<_Tp, _Alloc>::iterator, _Args&& ...) [with _Args = {cv::Point_<double>}; _Tp = cv::Point_<double>; _Alloc = std::allocator<cv::Point_<double> >]â€™:
/usr/include/c++/7/bits/vector.tcc:394:7: note: parameter passing for argument of type â€˜std::vector<cv::Point_<double> >::iterator {aka __gnu_cxx::__normal_iterator<cv::Point_<double>*, std::vector<cv::Point_<double> > >}â€™ changed in GCC 7.1
       vector<_Tp, _Alloc>::
       ^~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc: In member function â€˜void CVS_Floor_Detector::GetFloorPlane_Z_Angle(const std::vector<cv::Point3_<float> >&, cv::Size, const openni::VideoStream&)â€™:
/usr/include/c++/7/bits/vector.tcc:105:21: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<cv::Point_<double>*, std::vector<cv::Point_<double> > >â€™ changed in GCC 7.1
    _M_realloc_insert(end(), std::forward<_Args>(__args)...);
    ~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc: In member function â€˜cv::Mat CVS_Floor_Detector::GetFittedFakeFloorDepthMat(const std::vector<cv::Point3_<float> >&, cv::Size, const openni::VideoStream&)â€™:
/usr/include/c++/7/bits/vector.tcc:105:21: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<cv::Point_<double>*, std::vector<cv::Point_<double> > >â€™ changed in GCC 7.1
    _M_realloc_insert(end(), std::forward<_Args>(__args)...);
    ~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc: In member function â€˜void std::vector<_Tp, _Alloc>::_M_realloc_insert(std::vector<_Tp, _Alloc>::iterator, _Args&& ...) [with _Args = {AlertInfo}; _Tp = AlertInfo; _Alloc = std::allocator<AlertInfo>]â€™:
/usr/include/c++/7/bits/vector.tcc:394:7: note: parameter passing for argument of type â€˜std::vector<AlertInfo>::iterator {aka __gnu_cxx::__normal_iterator<AlertInfo*, std::vector<AlertInfo> >}â€™ changed in GCC 7.1
       vector<_Tp, _Alloc>::
       ^~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc:394:7: note: parameter passing for argument of type â€˜std::vector<AlertInfo>::iterator {aka __gnu_cxx::__normal_iterator<AlertInfo*, std::vector<AlertInfo> >}â€™ changed in GCC 7.1
/usr/include/c++/7/bits/vector.tcc: In member function â€˜std::vector<_Tp, _Alloc>::reference std::vector<_Tp, _Alloc>::emplace_back(_Args&& ...) [with _Args = {AlertInfo}; _Tp = AlertInfo; _Alloc = std::allocator<AlertInfo>]â€™:
/usr/include/c++/7/bits/vector.tcc:105:21: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<AlertInfo*, std::vector<AlertInfo> >â€™ changed in GCC 7.1
    _M_realloc_insert(end(), std::forward<_Args>(__args)...);
    ~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc: In member function â€˜void std::vector<_Tp, _Alloc>::_M_realloc_insert(std::vector<_Tp, _Alloc>::iterator, _Args&& ...) [with _Args = {Alert}; _Tp = Alert; _Alloc = std::allocator<Alert>]â€™:
/usr/include/c++/7/bits/vector.tcc:394:7: note: parameter passing for argument of type â€˜std::vector<Alert>::iterator {aka __gnu_cxx::__normal_iterator<Alert*, std::vector<Alert> >}â€™ changed in GCC 7.1
       vector<_Tp, _Alloc>::
       ^~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc: In member function â€˜std::vector<_Tp, _Alloc>::reference std::vector<_Tp, _Alloc>::emplace_back(_Args&& ...) [with _Args = {Alert}; _Tp = Alert; _Alloc = std::allocator<Alert>]â€™:
/usr/include/c++/7/bits/vector.tcc:105:21: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<Alert*, std::vector<Alert> >â€™ changed in GCC 7.1
    _M_realloc_insert(end(), std::forward<_Args>(__args)...);
    ~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc: In member function â€˜void std::vector<_Tp, _Alloc>::_M_range_insert(std::vector<_Tp, _Alloc>::iterator, _ForwardIterator, _ForwardIterator, std::forward_iterator_tag) [with _ForwardIterator = __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >; _Tp = SingleTracker; _Alloc = std::allocator<SingleTracker>]â€™:
/usr/include/c++/7/bits/vector.tcc:630:7: note: parameter passing for argument of type â€˜std::vector<SingleTracker>::iterator {aka __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >}â€™ changed in GCC 7.1
       vector<_Tp, _Alloc>::
       ^~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/vector.tcc:630:7: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
/usr/include/c++/7/bits/vector.tcc:630:7: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/vector:64:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/types.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:58,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Fore_Tracker.h:11,
                 from ../src/CVS_Fore_Tracker.cpp:1,
                 from ../src/amal4.cpp:1:
/usr/include/c++/7/bits/stl_vector.h: In static member function â€˜static std::vector<SingleTracker> CVS_AlertGenerator::GetCandidateDroppedVisitorBlobList(std::vector<SingleTracker>, std::vector<SingleTracker>)â€™:
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
/usr/include/c++/7/bits/stl_vector.h:1210:71: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
  return _M_erase(__beg + (__first - __cbeg), __beg + (__last - __cbeg));
                                                                       ^
/usr/include/c++/7/bits/stl_vector.h:1411:19: note: parameter passing for argument of type â€˜std::vector<SingleTracker>::iterator {aka __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >}â€™ changed in GCC 7.1
    _M_range_insert(__pos, __first, __last,
    ~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~
      std::__iterator_category(__first));
      ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_vector.h:1411:19: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
/usr/include/c++/7/bits/stl_vector.h:1411:19: note: parameter passing for argument of type â€˜std::vector<SingleTracker>::iterator {aka __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >}â€™ changed in GCC 7.1
    _M_range_insert(__pos, __first, __last,
    ~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~
      std::__iterator_category(__first));
      ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_vector.h:1411:19: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/algorithm:62:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/base.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:54,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Fore_Tracker.h:11,
                 from ../src/CVS_Fore_Tracker.cpp:1,
                 from ../src/amal4.cpp:1:
/usr/include/c++/7/bits/stl_algo.h: In function â€˜void std::__introsort_loop(_RandomAccessIterator, _RandomAccessIterator, _Size, _Compare) [with _RandomAccessIterator = __gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >; _Size = int; _Compare = __gnu_cxx::__ops::_Iter_comp_iter<CVS_Fore_Tracker::MergeTrakcers(double)::<lambda(const SingleTracker&, const SingleTracker&)> >]â€™:
/usr/include/c++/7/bits/stl_algo.h:1940:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
     __introsort_loop(_RandomAccessIterator __first,
     ^~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_algo.h:1940:5: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
In file included from /usr/include/c++/7/bits/stl_algo.h:61:0,
                 from /usr/include/c++/7/algorithm:62,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/base.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:54,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Fore_Tracker.h:11,
                 from ../src/CVS_Fore_Tracker.cpp:1,
                 from ../src/amal4.cpp:1:
/usr/include/c++/7/bits/stl_heap.h:408:19: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
    std::__pop_heap(__first, __last, __last, __comp);
    ~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
In file included from /usr/include/c++/7/algorithm:62:0,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core/base.hpp:53,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/core.hpp:54,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc.hpp:46,
                 from /home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include/opencv2/imgproc/imgproc.hpp:48,
                 from ../src/CVS_Fore_Tracker.h:11,
                 from ../src/CVS_Fore_Tracker.cpp:1,
                 from ../src/amal4.cpp:1:
/usr/include/c++/7/bits/stl_algo.h:1954:25: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
    std::__introsort_loop(__cut, __last, __depth_limit, __comp);
    ~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_algo.h:1672:23: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
       std::__make_heap(__first, __middle, __comp);
       ~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_algo.h: In member function â€˜void CVS_Fore_Tracker::MergeTrakcers(double)â€™:
/usr/include/c++/7/bits/stl_algo.h:1968:25: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
    std::__introsort_loop(__first, __last,
    ~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~
     std::__lg(__last - __first) * 2,
     ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
     __comp);
     ~~~~~~~              
/usr/include/c++/7/bits/stl_algo.h:1885:25: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
    std::__insertion_sort(__first, __first + int(_S_threshold), __comp);
    ~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
/usr/include/c++/7/bits/stl_algo.h:1890:23: note: parameter passing for argument of type â€˜__gnu_cxx::__normal_iterator<SingleTracker*, std::vector<SingleTracker> >â€™ changed in GCC 7.1
  std::__insertion_sort(__first, __last, __comp);
  ~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~
g++ -std=c++1z -Wl,--build-id -o VirtuAlertOrbbec amal1.o amal2.o amal3.o amal4.o -L/home/ubuntu/VirtuSense/alert_dependencies/OpenNI-Linux-Arm-2.3/Include -L/home/ubuntu/VirtuSense/alert_dependencies/OpenNI-Linux-Arm-2.3/Redist -L/home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/lib -lopencv_core -lstdc++fs -levdev -laudio -lopenal -lz -lopencv_videoio -lpthread -lcurl -lgomp -lopencv_bgsegm -lopencv_video -lopencv_imgcodecs -lOpenNI2 -lopencv_highgui -lopencv_imgproc
