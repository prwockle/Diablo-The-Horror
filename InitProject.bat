@if exist personal.props goto NEXT
@copy tools\personal.props personal.props
:NEXT
@if exist thehorror.vcxproj.user goto END
@copy tools\thehorror.vcxproj.user thehorror.vcxproj.user
:END
